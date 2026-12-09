/*
 * audio.h — Radius V4 audio playback (Music Maker / VS1053 on HUZZAH32)
 *
 * SD bus is shared with FTP — use sdBusy mutex in the main sketch.
 */

#ifndef AUDIO_H
#define AUDIO_H

#include "config.h"
#include "telemetry.h"
#include <SD.h>
#include <Adafruit_VS1053.h>

extern bool sdBusy;

char     _audioCurrentFile[65] = {0};
uint32_t _audioSampleRate       = 0;
uint8_t  _audioVolume           = 80;
bool     _audioLooping          = false;
bool     _audioSdReady          = false;
bool     _audioHwReady          = false;
uint8_t  _audioPlaybackState    = TRACK_STATE_STOPPED;
uint8_t  _lastAppliedVolume     = 255;
uint16_t _audioDuration         = 0;
uint32_t _audioStartMillis      = 0;
// pausePlaying(true) clears the library's playingMusic flag, which makes a
// paused track indistinguishable from a finished one inside audioUpdate().
// Track paused explicitly so loop-restart / natural-end cleanup never fire
// on a track that is merely paused.
bool     _audioPaused           = false;

Adafruit_VS1053_FilePlayer _musicMaker(
  MM_CS_PIN, MM_DCS_PIN, MM_DREQ_PIN, MM_SDCS_PIN);

bool audioIsPlaying() {
  return _musicMaker.playingMusic || _audioPaused;
}

// 0x8302 ArtAudioStatus is the primary, event-driven track telemetry.
// PTR (sendTrackTelemetry) is retained in telemetry.h but not the active path.
static void _notifyTrack(uint8_t state) {
  _audioPlaybackState = state;
  const char* name = (state == TRACK_STATE_STOPPED) ? "" : _audioCurrentFile;
  sendAudioStatus(state, name);
}

// SCI_VOL attenuation of 0xFE per channel (setVolume(254, 254) and above)
// is the VS1053's ANALOG POWERDOWN command, not just "very quiet" — once
// the analog stage is down, output can stay dead until a full reset.
// Never write 254: clamp all attenuation to 250 (-125 dB, inaudible,
// analog stage stays alive).
#define VS1053_MAX_SAFE_ATTENUATION 250

// Hardware effects (fx.h) hook: called whenever the final L/R attenuation is
// written, so pan can be applied on top of the master volume. Default: none.
static void (*_audioVolumeHook)(uint8_t vs1053vol) = nullptr;

static void _writeChipVolume(uint8_t vs1053vol) {
  if (vs1053vol > VS1053_MAX_SAFE_ATTENUATION) vs1053vol = VS1053_MAX_SAFE_ATTENUATION;
  if (_audioVolumeHook) { _audioVolumeHook(vs1053vol); return; }
  _musicMaker.setVolume(vs1053vol, vs1053vol);
}

static void _applyVolume(uint8_t volume) {
  if (volume == _lastAppliedVolume) return;
  _lastAppliedVolume = volume;
  _audioVolume = volume;
  _writeChipVolume((uint8_t)((100 - volume) * 254 / 100));
}

// The only allowed way to mute the chip directly. Invalidates the
// _lastAppliedVolume cache so the next _applyVolume() always writes —
// a bare mute leaves the cache claiming the old volume and
// _applyVolume() then skips the unmute (silent playback bug).
static void _muteChip() {
  _musicMaker.setVolume(VS1053_MAX_SAFE_ATTENUATION, VS1053_MAX_SAFE_ATTENUATION);
  _lastAppliedVolume = 255;
}

// Any reset clears SCI_BASS / SCI_MODE extras — fx.h re-applies its state.
static void (*_audioResetHook)() = nullptr;
// Every track start and loop restart re-sends the WAV header, and the chip
// reloads the header sample rate — fx.h re-applies varispeed immediately.
static void (*_audioTrackStartHook)() = nullptr;

static void _cancelPlayback() {
  // Aborting a WAV mid-stream leaves the decoder holding stale stream
  // state (stopPlaying only sets SM_CANCEL and walks away) — the next
  // track then decodes at the wrong rate and plays audibly slow (4.20).
  // Clear it with the library's full reset(), never a bare softReset():
  // a soft reset drops SCI_CLOCKF to 1.0x, at which the chip decodes
  // silently, and a manual CLOCKF write straight after can be dropped
  // while DREQ is low. reset() = softReset + settle + CLOCKF restore
  // (~300 ms, only on an explicit track switch or stop, never in the
  // streaming path). It sets chip volume to 40/40 — mute and invalidate.
  _musicMaker.stopPlaying();
  delay(5);
  _musicMaker.reset();
  _lastAppliedVolume = 255;
  _muteChip();
  if (_audioResetHook) _audioResetHook();
}

void audioInit() {
  Serial.println("[Audio] Music Maker FeatherWing (VS1053)");

  if (!_musicMaker.begin()) {
    Serial.println("[Audio] ERROR: VS1053 begin() failed");
    return;
  }

  _muteChip();  // start muted — unmuted when playback begins
  // No interrupt on ESP32 — SPI uses semaphores, can't be called from ISR.
  // feedBuffer() is called from audioUpdate() in the main loop instead.
  _audioHwReady = true;
  Serial.println("[Audio] VS1053 OK");

  if (!SD.begin(MM_SDCS_PIN)) {
    Serial.println("[Audio] WARNING: SD card not found — file playback unavailable");
    return;
  }
  Serial.println("[Audio] SD OK");
  _audioSdReady = true;
}

bool audioPlay(const char* filename, uint8_t volume, uint16_t duration = 0) {
  if (!_audioSdReady) {
    Serial.println("[Audio] ERROR: SD not ready");
    return false;
  }

  char trackPath[66];
  snprintf(trackPath, sizeof(trackPath), "%s%s", filename[0] == '/' ? "" : "/", filename);

  uint32_t incomingSampleRate = 0;
  {
    File f = SD.open(trackPath);
    if (!f) {
      Serial.print("[Audio] ERROR: file not found: ");
      Serial.println(trackPath);
      return false;
    }
    uint8_t header[28] = {0};
    f.read(header, 28);
    f.close();
    if (memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0) {
      Serial.print("[Audio] ERROR: not a WAV file: ");
      Serial.println(trackPath);
      return false;
    }
    if (memcmp(header + 12, "fmt ", 4) == 0) {
      memcpy(&incomingSampleRate, header + 24, 4);
    }
  }

  bool decoderReset = false;
  if (_musicMaker.playingMusic || _audioPaused) {
    _cancelPlayback();
    decoderReset = true;
  }
  _audioPaused = false;

  // VS1053 holds internal sample-rate state across tracks. After a natural
  // track end (no cancel above) a rate change still needs a full reset().
  // Never a bare softReset() here: reset() also restores SCI_CLOCKF with the
  // settle delays this hardware needs. It sets chip volume to 40/40, so
  // invalidate the cache to force _applyVolume() below to rewrite SCI_VOL.
  if (!decoderReset && incomingSampleRate != 0 && incomingSampleRate != _audioSampleRate) {
    Serial.printf("[Audio] Sample rate change %lu→%lu Hz — reset\n",
                  (unsigned long)_audioSampleRate, (unsigned long)incomingSampleRate);
    _musicMaker.reset();
    _lastAppliedVolume = 255;
    if (_audioResetHook) _audioResetHook();
  }
  _audioSampleRate = incomingSampleRate;

  strncpy(_audioCurrentFile, filename, 64);
  _audioCurrentFile[64] = '\0';
  _audioLooping = false;
  _audioDuration = duration;
  _audioStartMillis = millis();
  sdBusy = true;
  _applyVolume(volume);

  bool ok = _musicMaker.startPlayingFile(trackPath);
  if (!ok) {
    Serial.print("[Audio] ERROR: could not open ");
    Serial.println(trackPath);
    sdBusy = false;
    _audioCurrentFile[0] = '\0';
    _audioDuration = 0;
    _notifyTrack(TRACK_STATE_STOPPED);
  } else {
    Serial.print("[Audio] Playing: ");
    Serial.println(filename);
    if (_audioTrackStartHook) _audioTrackStartHook();
    _notifyTrack(TRACK_STATE_PLAYING);
  }
  return ok;
}

void audioStop() {
  if (_musicMaker.playingMusic || _audioPaused) _cancelPlayback();
  _audioPaused = false;
  _muteChip();
  _audioCurrentFile[0] = '\0';
  _audioLooping = false;
  _audioDuration = 0;
  _audioStartMillis = 0;
  _audioSampleRate = 0;
  sdBusy = false;
  _notifyTrack(TRACK_STATE_STOPPED);
  Serial.println("[Audio] Stopped");
}

void audioPause() {
  if (!_musicMaker.playingMusic) return;  // nothing playing (or already paused)
  _musicMaker.pausePlaying(true);
  _audioPaused = true;
  _muteChip();  // invalidates the volume cache (see _muteChip)
  _notifyTrack(TRACK_STATE_PAUSED);
  Serial.println("[Audio] Paused");
}

void audioSetVolume(uint8_t volume) {
  _applyVolume(volume);
}

void audioTestTone() {
  if (!_audioHwReady) return;
  if (_musicMaker.playingMusic) _musicMaker.stopPlaying();
  _audioPaused = false;
  _audioCurrentFile[0] = '\0';
  _audioLooping = false;
  _audioDuration = 0;
  _audioStartMillis = 0;
  sdBusy = false;
  Serial.println("[Audio] Test tone: 1kHz, 500ms");
  _musicMaker.sineTest(0x44, 500);
  // No volume or SCI write here: sineTest() calls reset() internally which
  // can leave DREQ low briefly; the library SCI write does not check DREQ, so any SCI
  // write immediately after sineTest() may be dropped and corrupt VS1053 state.
  // But reset() DID change the hardware volume — invalidate the volume
  // cache so the next play re-applies the requested volume. The reset hook
  // only flags fx.h to re-apply its registers later; it writes nothing now.
  _lastAppliedVolume = 255;
  _audioSampleRate = 0;  // sineTest's reset() cleared decoder state
  if (_audioResetHook) _audioResetHook();
  Serial.println("[Audio] Test tone complete");
}

void audioLoop(const char* filename, uint8_t volume, uint16_t duration = 0) {
  audioPlay(filename, volume, duration);
  _audioLooping = true;  // must be set after audioPlay() — audioPlay() resets it to false
}

void audioUpdate() {
  if (_audioDuration > 0 && _audioCurrentFile[0] != '\0') {
    if ((millis() - _audioStartMillis) >= (uint32_t)_audioDuration * 1000UL) {
      audioStop();
      return;
    }
  }

  if (_musicMaker.playingMusic) {
    _musicMaker.feedBuffer();
  } else if (_audioPaused) {
    // Paused: the codec holds position and the library's playingMusic flag
    // is false. This is NOT a track end — without this branch a paused
    // looping track restarts itself and a paused one-shot gets cleaned up.
  } else {
    if (_audioLooping && _audioCurrentFile[0] != '\0') {
      char trackPath[66];
      snprintf(trackPath, sizeof(trackPath), "%s%s",
               _audioCurrentFile[0] == '/' ? "" : "/", _audioCurrentFile);
      if (_musicMaker.startPlayingFile(trackPath)) {
        if (_audioTrackStartHook) _audioTrackStartHook();
        _notifyTrack(TRACK_STATE_PLAYING);
      }
    } else if (_audioCurrentFile[0] != '\0') {
      _muteChip();  // natural track end: hiss-kill, cache invalidated
      _audioCurrentFile[0] = '\0';
      _audioDuration = 0;
      sdBusy = false;
      _notifyTrack(TRACK_STATE_STOPPED);
    }
  }
}

const char* audioCurrentFile() {
  return _audioCurrentFile;
}

uint8_t audioPlaybackState() {
  return _audioPlaybackState;
}

bool audioSdIsReady() {
  return _audioSdReady;
}

uint16_t sdFileCount() {
  if (!_audioSdReady) return 0;
  File root = SD.open("/");
  if (!root) return 0;
  uint16_t count = 0;
  while (true) {
    File entry = root.openNextFile();
    if (!entry) break;
    if (!entry.isDirectory()) count++;
    entry.close();
  }
  root.close();
  return count;
}

#endif // AUDIO_H
