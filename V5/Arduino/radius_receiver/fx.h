/*
 * fx.h — VS1053 hardware audio effects (Marius Phase 5)
 * =====================================================
 * Real-time modulation of the playing WAV using only what the VS1053 on the
 * Music Maker FeatherWing can do in hardware. The decoded audio never passes
 * through the ESP32, so there is no DSP here — every effect is a chip
 * register write:
 *
 *   level        0–100     % of the playing volume (attenuation on top of it)
 *   pan          -100–100  L/R balance via separate SCI_VOL channels
 *   treble       -8–7      SCI_BASS ST_AMPLITUDE, 1.5 dB steps
 *   treble_freq  1–15      SCI_BASS ST_FREQLIMIT, kHz (boost/cut above)
 *   bass         0–15      SCI_BASS SB_AMPLITUDE, dB of bass enhancement
 *   bass_freq    2–15      SCI_BASS SB_FREQLIMIT, ×10 Hz (boost below)
 *   earspeaker   0–3       SCI_MODE EarSpeaker spatial processing (off..max)
 *   tremolo_depth 0–100    LFO on level (computed here, written as SCI_VOL)
 *   tremolo_rate  0.1–20   Hz
 *   autopan_depth 0–100    LFO on pan
 *   autopan_rate  0.1–20   Hz
 *
 * Sources of change:
 *   - Marius actions: {"type":"fx","param":"pan","value":-50}, {"type":"fx_reset"}
 *   - Marius accel mappings (actions.accel) — see marius.h
 *   - Serial console: "fx pan -50", "fx reset", "fx show"
 *
 * Safety rules (see audio.h for the history behind each):
 *   - Never write SCI_VOL 254+ (analog powerdown) — clamp to
 *     VS1053_MAX_SAFE_ATTENUATION via audio.h's _writeChipVolume path.
 *   - Never unmute a chip audio.h has muted (_lastAppliedVolume == 255).
 *   - Adafruit sciWrite() does not wait for DREQ, and DREQ is low for a while
 *     after any reset/sineTest. Every SCI write here first checks DREQ high
 *     and otherwise defers to the next fxUpdate().
 *   - Any chip reset clears SCI_BASS and the EarSpeaker bits; audio.h calls
 *     _audioResetHook, which only marks state dirty — the re-apply happens
 *     later in fxUpdate() once DREQ is high.
 *   - All writes happen on the main loop (fxUpdate), never from the BLE task.
 */

#ifndef FX_H
#define FX_H

#include "config.h"
#include "audio.h"
#include <math.h>

// SCI register / mode bits (not all exported by the Adafruit header)
#define FX_SCI_MODE   0x00
#define FX_SCI_BASS   0x02
#define FX_SM_EARSPEAKER_LO 0x0010
#define FX_SM_EARSPEAKER_HI 0x0080

// Volume LFO / smoothing tick. 50 Hz keeps tremolo smooth without hogging
// the SPI bus the SD card shares (one 2-byte SCI write per tick at most).
#define FX_TICK_MS 20

enum FxParam : uint8_t {
  FX_LEVEL = 0, FX_PAN, FX_TREBLE, FX_TREBLE_FREQ, FX_BASS, FX_BASS_FREQ,
  FX_EARSPEAKER, FX_TREMOLO_DEPTH, FX_TREMOLO_RATE, FX_AUTOPAN_DEPTH,
  FX_AUTOPAN_RATE, FX_PARAM_COUNT, FX_PARAM_INVALID = 255
};

struct FxParamInfo { const char* name; float minV; float maxV; float neutral; };

static const FxParamInfo FX_PARAMS[FX_PARAM_COUNT] = {
  { "level",          0.0f, 100.0f, 100.0f },
  { "pan",         -100.0f, 100.0f,   0.0f },
  { "treble",        -8.0f,   7.0f,   0.0f },
  { "treble_freq",    1.0f,  15.0f,  10.0f },
  { "bass",           0.0f,  15.0f,   0.0f },
  { "bass_freq",      2.0f,  15.0f,  10.0f },
  { "earspeaker",     0.0f,   3.0f,   0.0f },
  { "tremolo_depth",  0.0f, 100.0f,   0.0f },
  { "tremolo_rate",   0.1f,  20.0f,   4.0f },
  { "autopan_depth",  0.0f, 100.0f,   0.0f },
  { "autopan_rate",   0.1f,  20.0f,   0.5f },
};

static float    _fxTarget[FX_PARAM_COUNT];   // requested values
static float    _fxValue[FX_PARAM_COUNT];    // smoothed values actually applied
static bool     _fxRegsDirty   = true;       // SCI_BASS / SCI_MODE need a write
static bool     _fxVolDirty    = true;       // SCI_VOL needs a recompute
static uint16_t _fxLastBass    = 0xFFFF;
static uint8_t  _fxLastEs      = 0xFF;
static uint8_t  _fxLastL       = 0xFF;
static uint8_t  _fxLastR       = 0xFF;
static uint32_t _fxLastTickMs  = 0;
static float    _fxTremPhase   = 0.0f;       // radians
static float    _fxPanPhase    = 0.0f;
static bool     _fxSummaryChanged = true;

// Smoothing per tick for continuous params (level/pan): ~0.1 s to settle.
// Register params (bass/treble/earspeaker) are discrete and jump directly.
#define FX_SMOOTH 0.35f

static bool _fxIsContinuous(uint8_t p) {
  return p == FX_LEVEL || p == FX_PAN;
}

uint8_t fxParamFromName(const char* name) {
  if (!name) return FX_PARAM_INVALID;
  for (uint8_t i = 0; i < FX_PARAM_COUNT; i++) {
    if (strcasecmp(name, FX_PARAMS[i].name) == 0) return i;
  }
  return FX_PARAM_INVALID;
}

const char* fxParamName(uint8_t p) {
  return p < FX_PARAM_COUNT ? FX_PARAMS[p].name : "?";
}

float fxGet(uint8_t p) { return p < FX_PARAM_COUNT ? _fxTarget[p] : 0.0f; }

void fxSet(uint8_t p, float v) {
  if (p >= FX_PARAM_COUNT) return;
  const FxParamInfo& info = FX_PARAMS[p];
  if (v < info.minV) v = info.minV;
  if (v > info.maxV) v = info.maxV;
  if (_fxTarget[p] == v) return;
  _fxTarget[p] = v;
  if (!_fxIsContinuous(p)) _fxValue[p] = v;
  switch (p) {
    case FX_TREBLE: case FX_TREBLE_FREQ: case FX_BASS: case FX_BASS_FREQ:
    case FX_EARSPEAKER:
      _fxRegsDirty = true; break;
    default:
      _fxVolDirty = true; break;
  }
  _fxSummaryChanged = true;
}

void fxReset() {
  for (uint8_t i = 0; i < FX_PARAM_COUNT; i++) fxSet(i, FX_PARAMS[i].neutral);
  for (uint8_t i = 0; i < FX_PARAM_COUNT; i++) _fxValue[i] = _fxTarget[i];
  _fxTremPhase = 0.0f;
  _fxPanPhase  = 0.0f;
  _fxRegsDirty = true;
  _fxVolDirty  = true;
}

static bool _fxDreqHigh() {
  return digitalRead(MM_DREQ_PIN) == HIGH;
}

// Linear gain (0..1] → extra SCI_VOL attenuation steps (0.5 dB each).
static uint8_t _fxGainToSteps(float g) {
  if (g <= 0.0005f) return 254;               // effectively silent (clamped later)
  if (g >= 1.0f) return 0;
  float steps = -40.0f * log10f(g);           // 20·log10 dB × 2 steps/dB
  if (steps > 254.0f) steps = 254.0f;
  return (uint8_t)(steps + 0.5f);
}

// Splits the master attenuation into L/R with the current pan/level/LFO
// offsets. force=true skips the last-written cache: audio.h mutes the chip
// directly (_muteChip / reset) behind this cache, so its unmute writes must
// always reach the chip or playback stays silent (same failure class as the
// 4.19 volume-cache bug).
static void _fxWriteVolumeImpl(uint8_t baseAtten, bool force) {
  float level = _fxValue[FX_LEVEL] / 100.0f;

  // Tremolo: gain dips by up to depth at the LFO trough.
  float tremDepth = _fxValue[FX_TREMOLO_DEPTH] / 100.0f;
  float trem = 1.0f - tremDepth * (0.5f + 0.5f * sinf(_fxTremPhase));

  // Pan + autopan, equal-power, normalised so centre is 0 dB per side.
  float pan = _fxValue[FX_PAN] / 100.0f +
              (_fxValue[FX_AUTOPAN_DEPTH] / 100.0f) * sinf(_fxPanPhase);
  if (pan < -1.0f) pan = -1.0f;
  if (pan >  1.0f) pan =  1.0f;
  float angle = (pan + 1.0f) * (float)M_PI / 4.0f;   // 0..π/2
  float gl = cosf(angle) * 1.41421356f;
  float gr = sinf(angle) * 1.41421356f;
  if (gl > 1.0f) gl = 1.0f;
  if (gr > 1.0f) gr = 1.0f;

  float common = level * trem;
  uint16_t l = (uint16_t)baseAtten + _fxGainToSteps(common * gl);
  uint16_t r = (uint16_t)baseAtten + _fxGainToSteps(common * gr);
  if (l > VS1053_MAX_SAFE_ATTENUATION) l = VS1053_MAX_SAFE_ATTENUATION;
  if (r > VS1053_MAX_SAFE_ATTENUATION) r = VS1053_MAX_SAFE_ATTENUATION;

  if (!force && (uint8_t)l == _fxLastL && (uint8_t)r == _fxLastR) return;
  if (!_fxDreqHigh()) { _fxVolDirty = true; return; }   // retry next tick
  _musicMaker.setVolume((uint8_t)l, (uint8_t)r);
  _fxLastL = (uint8_t)l;
  _fxLastR = (uint8_t)r;
}

// audio.h hook — every master-volume write from audio.h is forced.
static void _fxWriteVolume(uint8_t baseAtten) { _fxWriteVolumeImpl(baseAtten, true); }

static void _fxOnChipReset() {
  // Never touch SCI here — the chip may still have DREQ low. Mark dirty and
  // let fxUpdate() re-apply once it is safe.
  _fxLastBass = 0xFFFF;
  _fxLastEs   = 0xFF;
  _fxLastL    = 0xFF;
  _fxLastR    = 0xFF;
  _fxRegsDirty = true;
  _fxVolDirty  = true;
}

static uint16_t _fxBassRegister() {
  int st_amp  = (int)lroundf(_fxValue[FX_TREBLE]);       // -8..7, 4-bit signed
  int st_freq = (int)lroundf(_fxValue[FX_TREBLE_FREQ]);  // 1..15
  int sb_amp  = (int)lroundf(_fxValue[FX_BASS]);         // 0..15
  int sb_freq = (int)lroundf(_fxValue[FX_BASS_FREQ]);    // 2..15
  return (uint16_t)(((st_amp & 0x0F) << 12) | ((st_freq & 0x0F) << 8) |
                    ((sb_amp & 0x0F) << 4)  |  (sb_freq & 0x0F));
}

static void _fxApplyRegisters() {
  if (!_audioHwReady || !_fxDreqHigh()) return;   // stay dirty, retry
  uint16_t bass = _fxBassRegister();
  if (bass != _fxLastBass) {
    _musicMaker.sciWrite(FX_SCI_BASS, bass);
    _fxLastBass = bass;
    if (!_fxDreqHigh()) return;                   // finish next tick
  }
  uint8_t es = (uint8_t)lroundf(_fxValue[FX_EARSPEAKER]);
  if (es != _fxLastEs) {
    uint16_t mode = _musicMaker.sciRead(FX_SCI_MODE);
    mode &= ~(FX_SM_EARSPEAKER_LO | FX_SM_EARSPEAKER_HI);
    if (es & 0x01) mode |= FX_SM_EARSPEAKER_LO;
    if (es & 0x02) mode |= FX_SM_EARSPEAKER_HI;
    mode |= VS1053_MODE_SM_SDINEW;                // never drop native SPI mode
    _musicMaker.sciWrite(FX_SCI_MODE, mode);
    _fxLastEs = es;
  }
  _fxRegsDirty = false;
}

static bool _fxLfoActive() {
  return _fxValue[FX_TREMOLO_DEPTH] > 0.0f || _fxValue[FX_AUTOPAN_DEPTH] > 0.0f;
}

void fxInit() {
  for (uint8_t i = 0; i < FX_PARAM_COUNT; i++) {
    _fxTarget[i] = FX_PARAMS[i].neutral;
    _fxValue[i]  = FX_PARAMS[i].neutral;
  }
  _audioVolumeHook = _fxWriteVolume;
  _audioResetHook  = _fxOnChipReset;
  _fxOnChipReset();
}

// Main-loop tick. Cheap when idle: returns immediately unless a tick is due.
void fxUpdate() {
  uint32_t now = millis();
  if ((uint32_t)(now - _fxLastTickMs) < FX_TICK_MS) return;
  float dt = (now - _fxLastTickMs) / 1000.0f;
  if (dt > 0.2f) dt = 0.2f;
  _fxLastTickMs = now;

  // Smooth continuous params toward their targets.
  for (uint8_t i = 0; i < FX_PARAM_COUNT; i++) {
    if (!_fxIsContinuous(i)) continue;
    float d = _fxTarget[i] - _fxValue[i];
    if (fabsf(d) > 0.05f) {
      _fxValue[i] += d * FX_SMOOTH;
      _fxVolDirty = true;
    } else if (d != 0.0f) {
      _fxValue[i] = _fxTarget[i];
      _fxVolDirty = true;
    }
  }
  // Rates/depths of the LFOs change instantly.
  _fxValue[FX_TREMOLO_DEPTH] = _fxTarget[FX_TREMOLO_DEPTH];
  _fxValue[FX_TREMOLO_RATE]  = _fxTarget[FX_TREMOLO_RATE];
  _fxValue[FX_AUTOPAN_DEPTH] = _fxTarget[FX_AUTOPAN_DEPTH];
  _fxValue[FX_AUTOPAN_RATE]  = _fxTarget[FX_AUTOPAN_RATE];

  if (_fxLfoActive()) {
    _fxTremPhase += 2.0f * (float)M_PI * _fxValue[FX_TREMOLO_RATE] * dt;
    _fxPanPhase  += 2.0f * (float)M_PI * _fxValue[FX_AUTOPAN_RATE] * dt;
    if (_fxTremPhase > 2.0f * (float)M_PI) _fxTremPhase -= 2.0f * (float)M_PI;
    if (_fxPanPhase  > 2.0f * (float)M_PI) _fxPanPhase  -= 2.0f * (float)M_PI;
    _fxVolDirty = true;
  }

  if (_fxRegsDirty) _fxApplyRegisters();

  // Re-split the master volume — but never unmute a chip audio.h muted.
  if (_fxVolDirty && audioIsPlaying() && _lastAppliedVolume != 255) {
    _fxVolDirty = false;
    _fxWriteVolumeImpl((uint8_t)((100 - _audioVolume) * 254 / 100), false);
  }
}

// Short status line for the TFT / serial, e.g. "P-40 L80 T+3 B10 E2 tr50".
// Returns true if it changed since the last call.
bool fxSummary(char* out, size_t len) {
  snprintf(out, len, "P%+d L%d T%+d B%d E%d tr%d ap%d",
           (int)lroundf(_fxTarget[FX_PAN]),
           (int)lroundf(_fxTarget[FX_LEVEL]),
           (int)lroundf(_fxTarget[FX_TREBLE]),
           (int)lroundf(_fxTarget[FX_BASS]),
           (int)lroundf(_fxTarget[FX_EARSPEAKER]),
           (int)lroundf(_fxTarget[FX_TREMOLO_DEPTH]),
           (int)lroundf(_fxTarget[FX_AUTOPAN_DEPTH]));
  bool changed = _fxSummaryChanged;
  _fxSummaryChanged = false;
  return changed;
}

void fxPrint() {
  Serial.println("[FX] current values:");
  for (uint8_t i = 0; i < FX_PARAM_COUNT; i++) {
    Serial.printf("[FX]   %-14s %7.2f  (%g..%g)\n", FX_PARAMS[i].name,
                  _fxTarget[i], FX_PARAMS[i].minV, FX_PARAMS[i].maxV);
  }
}

// ── Serial console (bench testing without a Puck) ─────────────────────
//   fx <param> <value>   set a parameter, e.g. "fx pan -60"
//   fx reset             all parameters to neutral
//   fx show              print current values
static char    _fxSerialBuf[48];
static uint8_t _fxSerialLen = 0;

static void _fxHandleSerialLine(char* line) {
  while (*line == ' ') line++;
  if (strncasecmp(line, "fx", 2) != 0) return;
  char* rest = line + 2;
  while (*rest == ' ') rest++;
  if (*rest == '\0' || strcasecmp(rest, "show") == 0) { fxPrint(); return; }
  if (strcasecmp(rest, "reset") == 0) { fxReset(); Serial.println("[FX] reset"); return; }
  char* sp = strchr(rest, ' ');
  if (!sp) { Serial.println("[FX] usage: fx <param> <value> | fx reset | fx show"); return; }
  *sp = '\0';
  uint8_t p = fxParamFromName(rest);
  if (p == FX_PARAM_INVALID) { Serial.printf("[FX] unknown param '%s'\n", rest); return; }
  fxSet(p, atof(sp + 1));
  Serial.printf("[FX] %s = %.2f\n", fxParamName(p), fxGet(p));
}

void fxSerialPoll() {
  // Bounded per call so a paste can never starve the VS1053 feed.
  for (uint8_t n = 0; n < 16 && Serial.available(); n++) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      _fxSerialBuf[_fxSerialLen] = '\0';
      if (_fxSerialLen) _fxHandleSerialLine(_fxSerialBuf);
      _fxSerialLen = 0;
    } else if (_fxSerialLen < sizeof(_fxSerialBuf) - 1) {
      _fxSerialBuf[_fxSerialLen++] = c;
    }
  }
}

#endif // FX_H
