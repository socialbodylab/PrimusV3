# Marius — Reference

Marius is a BLE performance controller layer for a Radius audio device. A Puck.js v2 worn
by a performer sends button and accelerometer events over Bluetooth; the Radius receives
them, reads an action map from `/marius.json` on its SD card, and fires the configured
actions — local audio playback, OSC to the sender, Art-Net audio to another Radius, or
Art-Net DMX to an LED receiver.

## System architecture

```
[Puck.js v2]
  Button press/release  → "btn/press" / "btn/release"  over BLE UART (NUS)
  Accelerometer (held)  → "accel x y z" at 12.5 Hz     over BLE UART
  Triple-tap            → "btn/sleep" then NRF.sleep()
        ↓  BLE (Nordic UART Service)
[Radius device — ESP32-S3 or HUZZAH32]
  marius.h    — BLE central: scan → connect → subscribe to NUS notifications
  marius.json — action map on SD card (loaded at boot, hot-reloaded via FTP)
  action dispatch:
    • audio_play / audio_stop   → local VS1053 via audio.h
    • osc                       → UDP OSC 1.0 packet to sender
    • artnet_audio              → ArtAudioCmd (0x8300) to a Radius device
    • artnet_dmx                → ArtDmx (0x5000) to an LED receiver
        ↓  WiFi / Art-Net / OSC
[Sender / other Radius / LED receivers]
```

Marius mode activates automatically at boot when `/marius.json` is present on the SD card.
If the file is absent the device operates as a normal Radius. The Marius BLE screen (Screen 5
on ESP32-S3 V2) shows scan/connect status and the last event; D2 reverts BLE for the session.

---

## Puck.js BLE UART messages

| Message | When sent |
|---|---|
| `btn/press` | Button pressed down |
| `btn/release` | Button released |
| `accel x y z` | 12.5 Hz while button held; x/y/z are float g values |
| `btn/sleep` | Triple-tap detected — sent just before `NRF.sleep()` |

**Triple-tap sleep**: three complete press+release cycles within 800 ms.
`NRF.sleep()` turns off the BLE radio; the CPU and `setWatch` keep running.

**Wake**: the next button press calls `NRF.wake()` to restore BLE advertising and returns
without firing a cue. The Radius receives `btn/sleep` and immediately disconnects and
restarts scanning so it is ready before the user wakes the Puck.

---

## `marius.json` format

File lives at `/marius.json` on the Radius SD card. Loaded at boot; reloaded automatically
within 5 seconds when FTP uploads a new version (file-size change detection).

```json
{
  "puck_name": "Puck.js d8c8",
  "actions": {
    "press":       [...],
    "release":     [...],
    "press_cycle": [...],
    "accel":       [...]
  },
  "accel_on_release": "hold"
}
```

| Field | Description |
|---|---|
| `puck_name` | BLE advertised name of the Puck to connect to |
| `actions.press` | All listed actions fire on every button press |
| `actions.release` | All listed actions fire on every button release |
| `actions.press_cycle` | One action fires per press, advancing round-robin through the list |
| `actions.accel` | Accelerometer → hardware FX mappings (see **Hardware audio effects**) |
| `accel_on_release` | `"hold"` (default) keeps the last FX value when the button is released; `"reset"` returns mapped params to neutral |

`press` and `press_cycle` are independent. Both can be defined and both will fire on a press.
Each event's actions are an array; up to 8 actions per event are supported.

---

## Action types

### `audio_play`
Play or loop a WAV file on the local Radius device.

```json
{ "type": "audio_play", "file": "drone.wav", "volume": 80, "loop": true }
```

| Field | Required | Notes |
|---|---|---|
| `file` | yes | WAV filename on the SD card |
| `volume` | no | 0–100; omit to use the device's current volume |
| `loop` | no | `true` to loop continuously; default `false` |

---

### `audio_stop`
Stop local audio playback.

```json
{ "type": "audio_stop" }
```

No additional fields.

---

### `osc`
Send an OSC 1.0 address-only message over UDP.

```json
{ "type": "osc", "address": "/cue/1", "target_ip": "192.168.8.10", "target_port": 53001 }
```

| Field | Required | Notes |
|---|---|---|
| `address` | yes | OSC address string, e.g. `/cue/1`, `/stop` |
| `target_ip` | no | Defaults to sender IP (from Art-Net discovery) |
| `target_port` | no | Defaults to 53001 |

---

### `artnet_audio`
Send an `ArtAudioCmd` (opcode `0x8300`) to a Radius device.

```json
{ "type": "artnet_audio", "cmd": 1, "file": "hit.wav", "volume": 90, "target_ip": "192.168.8.151" }
```

| Field | Required | Notes |
|---|---|---|
| `cmd` | yes | Audio command (see table below) |
| `file` | yes for cmd 1/2 | WAV filename; required for play and loop |
| `volume` | no | 0–100 |
| `target_ip` | no | Defaults to sender IP |

| `cmd` | Action |
|---|---|
| 0 | Stop |
| 1 | Play |
| 2 | Loop |
| 3 | Pause |
| 4 | Set volume |
| 5 | Test tone |
| 6 | Play cue (resolved from `/cues.json` on target SD) |
| 7 | Loop cue |

---

### `artnet_dmx`
Send an `ArtDmx` (opcode `0x5000`) packet setting a single channel value.

```json
{ "type": "artnet_dmx", "universe": 0, "channel": 1, "value": 255, "target_ip": "192.168.8.103" }
```

| Field | Required | Notes |
|---|---|---|
| `universe` | yes | 0-based Art-Net universe |
| `channel` | yes | 1–512 |
| `value` | yes | 0–255 |
| `target_ip` | no | Defaults to sender IP (sender routes to LED receivers and tracks state) |

---

### `fx`
Set one hardware audio effect parameter (see **Hardware audio effects** below).

```json
{ "type": "fx", "param": "earspeaker", "value": 3 }
```

| Field | Required | Notes |
|---|---|---|
| `param` | yes | One of the FX parameter names |
| `value` | yes | Number; clamped to the parameter's range |

### `fx_reset`
Return every FX parameter to neutral.

```json
{ "type": "fx_reset" }
```

---

## Hardware audio effects

Firmware 4.21+ (`V5/Arduino/radius_receiver/fx.h`). The VS1053 on the Music Maker decodes
the WAV itself, so the audio never passes through the ESP32. These effects therefore
only use controls built into the chip (register writes) plus a slow LFO computed on
the ESP32. There is no reverb, delay or pitch shift on this hardware.

| Param | Range | Neutral | What it does |
|---|---|---|---|
| `level` | 0–100 | 100 | % of the playing volume (extra attenuation on top of it) |
| `pan` | -100–100 | 0 | Equal-power L/R balance (separate SCI_VOL channels) |
| `treble` | -8–7 | 0 | Treble boost/cut, 1.5 dB steps (SCI_BASS) |
| `treble_freq` | 1–15 | 10 | Treble corner, kHz |
| `bass` | 0–15 | 0 | Bass enhancement, dB (SCI_BASS) |
| `bass_freq` | 2–15 | 10 | Bass corner, ×10 Hz (20–150 Hz) |
| `tone` | -100–100 | 0 | One-knob dark ↔ light: -100 = treble -12 dB above 1 kHz + bass +10 dB; +100 = treble +10.5 dB above 3 kHz. Overrides `treble`/`bass` while ≠ 0 |
| `speed` | 0.25–2.0 | 1.0 | Varispeed: speed **and** pitch together, tape-style (SCI_AUDATA sample rate) |
| `pitch` | -24–12 | 0 | Same mechanism in semitones; multiplies with `speed` |
| `vibrato_depth` | 0–100 | 0 | Cents of LFO on the playback rate |
| `vibrato_rate` | 0.1–20 | 5 | Hz |
| `earspeaker` | 0–3 | 0 | EarSpeaker spatial widening (headphones; not used in the examples) |
| `tremolo_depth` | 0–100 | 0 | LFO on level, in dB: 100 = 60 dB dip (≈ silence at the trough) |
| `tremolo_rate` | 0.1–40 | 4 | Hz |
| `autopan_depth` | 0–100 | 0 | LFO on pan |
| `autopan_rate` | 0.1–40 | 0.5 | Hz (above ~15 Hz it becomes a buzzy roughness rather than movement) |

Things to know:
- Effects are heard only while a track is playing. They persist across tracks
  until changed or reset, and are re-applied after the chip resets on a track switch.
- `level`, `pan` and the LFOs run on the device at 200 Hz, and `level`/`pan` are smoothed, so
  12.5 Hz accel data does not step audibly. `tone`/`treble`/`bass`/`earspeaker` are 4-bit chip
  registers, so slow sweeps move in small steps.
- Varispeed limits: the rate register is 16-bit, so the top is 65534 Hz (about +6.9 semitones
  on 44.1 kHz files); slower has no practical limit. Faster playback reads the SD card faster,
  so listen for dropouts above ~1.3×. Pitch and speed cannot be separated on this chip.
- VS1053 bass can only boost (no cut); "darker" comes from cutting treble with a low corner.
- Overdrive: volume 100 + `bass 15` + `treble 7` clips the chip — crude, but it is distortion.
- Mono files: `pan` and `autopan` still work (they set each channel's level), but
  `earspeaker` needs stereo material to do anything.
- EarSpeaker is designed for headphones; on a single speaker it is subtle.
- Treble and bass boosts can clip loud material. Leave headroom (volume ~80) when using them.

### `actions.accel` — motion mappings

Each entry maps one accelerometer source onto one FX parameter, linearly, clamped:

```json
{ "type": "fx", "source": "roll", "param": "pan", "in": [-60, 60], "out": [-100, 100] }
```

| Field | Required | Notes |
|---|---|---|
| `source` | yes | `x`, `y`, `z` (g), `mag` (g, ~1.0 at rest), `shake` (abs(mag-1), 0 at rest), `pitch` / `roll` (degrees), `pitch_abs` / `roll_abs` (degrees away from flat, either direction) |
| `param` | yes | Any FX parameter |
| `in` | no | Input range `[lo, hi]`, or `[lo, mid, hi]` for two segments; default `[-1, 1]` |
| `out` | no | Output range, same number of points as `in`; default is the parameter's full range. Reverse it to invert. The 3-point form gives different slopes either side of a centre, e.g. `"in": [-60, 0, 25], "out": [-24, 0, 6]`. |

Up to 8 mappings. The Puck sends accel only **while the button is held**, so the
gesture is "hold and move". On release the values hold, or return to neutral with
`"accel_on_release": "reset"`.

### About `shake`

`shake` is how far the total acceleration differs from 1 g. Held still at any angle the Puck
only feels gravity, so shake is ~0; quick flicks, jabs, taps and sudden stops push it up
(roughly 0.1 for a gentle flick, 0.5–1+ for a sharp jolt). The Puck reports at 12.5 Hz, so
fast vibration is undersampled — shake reads as "how violent is the movement right now",
not as a steady tremor rate.

The accelerometer cannot tell gravity from movement. `pitch` and `roll` assume the only
force is gravity, so **while you shake, the pitch/roll readings jump around too** — any
tilt mappings will wobble during a shake. Pitch/speed/pan/level are smoothed (~60 ms), which
softens but does not remove this. Use shake for gestures where that wobble is fine (or
desirable), or give it its own parameter and keep tilt gestures slow.

### Bench testing without a Puck

Open the serial monitor at 115200 baud and type:

```
fx show                 # print all parameters
fx pan -80
fx tremolo_depth 60
fx tremolo_rate 6
fx tone -100
fx autopan_depth 100
fx autopan_rate 12
fx reset
```

Start a looping track from Radius Central first so you can hear the changes.
On the V2 TFT, the Marius screen (press D0 until it appears) shows the live FX values.

---

## Routing defaults

All network actions (`osc`, `artnet_audio`, `artnet_dmx`) default to sending to the sender IP,
which the Radius learns automatically from incoming Art-Net discovery packets. The sender acts
as a central hub for routing, state tracking, and the Net Log.

`target_ip` can be set per-action for direct device-to-device sends — useful for low-latency
cases like one Radius triggering audio on another without involving the sender. Use sparingly;
direct sends bypass the sender's state tracking and Net Log.

Network actions are silently skipped if no destination is available (no `target_ip` set and
sender not yet discovered). This resolves itself once the Radius receives its first Art-Net
packet from the sender.

---

## Examples

### Alternating cues on each press
```json
{
  "puck_name": "Puck.js d8c8",
  "actions": {
    "press_cycle": [
      { "type": "osc", "address": "/cue/1" },
      { "type": "osc", "address": "/cue/3" }
    ]
  }
}
```

### Press plays, release stops
```json
{
  "puck_name": "Puck.js d8c8",
  "actions": {
    "press":   [{ "type": "audio_play", "file": "drone.wav", "volume": 80, "loop": true }],
    "release": [{ "type": "audio_stop" }]
  }
}
```

### Press triggers audio and LED flash
```json
{
  "puck_name": "Puck.js d8c8",
  "actions": {
    "press": [
      { "type": "audio_play", "file": "hit.wav", "volume": 90 },
      { "type": "artnet_dmx", "universe": 0, "channel": 1, "value": 255 }
    ],
    "release": [
      { "type": "artnet_dmx", "universe": 0, "channel": 1, "value": 0 }
    ]
  }
}
```

### Direct LED control bypassing sender
```json
{
  "puck_name": "Puck.js d8c8",
  "actions": {
    "press":   [{ "type": "artnet_dmx", "target_ip": "192.168.8.103", "universe": 0, "channel": 1, "value": 255 }],
    "release": [{ "type": "artnet_dmx", "target_ip": "192.168.8.103", "universe": 0, "channel": 1, "value": 0 }]
  }
}
```

### Trigger audio on a second Radius
```json
{
  "puck_name": "Puck.js d8c8",
  "actions": {
    "press":   [{ "type": "artnet_audio", "cmd": 1, "file": "hit.wav", "volume": 85, "target_ip": "192.168.8.151" }],
    "release": [{ "type": "artnet_audio", "cmd": 0, "target_ip": "192.168.8.151" }]
  }
}
```

---

### Tilt to pan, pitch to tone, shake for tremolo
Start a looping track from Radius Central, then hold the button and move.
(`marius_fx_tilt.json` in this folder.)
```json
{
  "puck_name": "Puck.js d8c8",
  "accel_on_release": "reset",
  "actions": {
    "accel": [
      { "type": "fx", "source": "roll",  "param": "pan",           "in": [-60, 60],   "out": [-100, 100] },
      { "type": "fx", "source": "pitch", "param": "tone",          "in": [-60, 60],   "out": [-100, 100] },
      { "type": "fx", "source": "shake", "param": "tremolo_depth", "in": [0.05, 1.0], "out": [0, 100] }
    ]
  }
}
```

---

## Hot-reload

Upload a new `marius.json` via FTP while the device is running and it will be picked up
within 5 seconds without a reboot. FTP is available at the device IP on port 21
(credentials: `radius` / `radius`). The reload is skipped if the SD is busy with audio
playback and retried on the next 5-second poll.

```bash
curl -T marius.json ftp://192.168.8.150/marius.json --user radius:radius
```

The reload is detected by file size change. If you upload a file with the exact same byte
count, the reload will not trigger — in practice any real edit changes the size.

---

## BLE + WiFi coexistence

ESP32 shares the 2.4 GHz radio between WiFi and BLE. NimBLE-Arduino handles coexistence
automatically via the ESP-IDF controller. For Marius the BLE data rate is low (button events
+ 12.5 Hz accel) so contention with WiFi is negligible in practice.
