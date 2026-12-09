"""Source-level contract tests for the Radius receiver firmware.

Each assertion pins a hardware lesson that cannot be caught by running
Python — ordering-sensitive one-liners that have regressed before (or
did regress when the code was ported from V3.6 to V4):

- 9a104fb: WiFi.setSleep(false) must run AFTER connect; WPA association
  resets modem sleep, causing intermittent UDP loss on HUZZAH32
- 07c4c8e: delay after stopPlaying() so the VS1053 flushes before the
  next file header (pitch bug / silence on re-fire)
- db64bed: _audioLooping must be set AFTER audioPlay(), which resets it
- a51b8f9 + July 2026: the AudioStatus packet carries a 64-char filename
  and must be transmitted at full length (write(buf, 46) truncated names)
- 6bb5750: no setVolume()/sciWrite() after sineTest() at runtime — sciWrite
  does not gate on DREQ, so a write while DREQ is low corrupts SCI state and
  silences the chip until power cycle
- 695f078: no bare softReset() / no setVolume(254) analog-powerdown writes;
  every reset() and hard mute must invalidate the volume cache
"""

import os
import re
import sys
import unittest

FIRMWARE_DIR = os.path.normpath(
    os.path.join(os.path.dirname(__file__), "..", "..", "Arduino", "radius_receiver")
)


def read_source(filename):
    with open(os.path.join(FIRMWARE_DIR, filename), encoding="utf-8") as f:
        return f.read()


def function_body(source, signature):
    """Return the source slice from a function signature to the next
    top-level function definition (good enough for ordering assertions)."""
    start = source.index(signature)
    match = re.search(r"\n(?:void|bool|int|const|uint)", source[start + len(signature):])
    end = start + len(signature) + (match.start() if match else len(source))
    return source[start:end]


class ConfigContracts(unittest.TestCase):
    # (show-info-caps opcode/len contract omitted — that caps format is npuckett's.)

    def test_battery_monitor_and_caps_for_rv1(self):
        # HUZZAH32 (rv1) has the A13 VBAT/2 divider; RADIUS_BATTERY_MONITOR
        # gates battery.h, and the caps advertise B (battery via PRS).
        config = read_source("config.h")
        self.assertRegex(config, r"#define\s+RADIUS_BATTERY_MONITOR\s+1")
        battery = read_source("battery.h")
        self.assertRegex(battery, r"#define\s+RADIUS_BATTERY_PIN\s+A13")
        self.assertIn('"RIHASB"', config)

    def test_radius_show_port_matches_sender(self):
        # Lane model: Radius audio rides the Show lane (PORT_SHOW_DEFAULT in
        # config.h, off the 6454 discovery/LED port). Firmware and sender must
        # agree on it or audio never reaches the node.
        sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
        from artnet import RADIUS_ARTNET_PORT
        config = read_source("config.h")
        match = re.search(r"#define\s+PORT_SHOW_DEFAULT\s+(\d+)", config)
        self.assertIsNotNone(match, "PORT_SHOW_DEFAULT define missing from config.h")
        self.assertEqual(int(match.group(1)), RADIUS_ARTNET_PORT)


class ReceiverSketchContracts(unittest.TestCase):
    def setUp(self):
        self.ino = read_source("radius_receiver.ino")

    def test_audio_status_packet_sent_at_full_length(self):
        # write(buf, 46) truncated filenames at 33 chars on the wire.
        # V5 sends 0x8302 on the udpFps back-channel socket.
        self.assertIn("udpFps.write(buf, sizeof(buf))", self.ino)
        self.assertNotIn("udpFps.write(buf, 46)", self.ino)

    def test_audio_status_filename_field_is_64_bytes(self):
        body = function_body(self.ino, "void sendAudioStatus(")
        self.assertIn("strncpy((char*)&buf[13], filename, 64)", body)

    def test_wifi_sleep_disabled_after_connect(self):
        # Calling it only before WiFi.begin() is not enough — association
        # resets modem sleep. It must also run in checkWifiConnection().
        body = function_body(self.ino, "void checkWifiConnection()")
        self.assertIn("WiFi.setSleep(false)", body)

    def test_show_info_handled_and_loaded_at_boot(self):
        # ArtShowInfo must be dispatched from the packet router and the
        # stored names loaded from NVS at boot, or writes silently vanish
        # on restart.
        self.assertIn("handleArtShowInfo(data, len, remoteAddr)", self.ino)
        self.assertIn("loadStoredShowInfo();", self.ino)
        self.assertIn('prefs.putString("characterName"', self.ino)
        self.assertIn('prefs.putString("performerName"', self.ino)

    def test_battery_sampling_never_blocks_audio(self):
        # Radius audio is main-loop fed (no DREQ interrupt); the VS1053 FIFO
        # drains in ~11.6 ms. Battery sampling must be exactly one ADC
        # one-shot per PRS tick — no multi-sample loops, no delay().
        self.assertIn('#include "battery.h"', self.ino)
        self.assertIn("radiusBatterySample(wifiConnected);", self.ino)
        battery = read_source("battery.h")
        body = function_body(battery, "static void radiusBatterySample(")
        self.assertEqual(body.count("analogReadMilliVolts("), 1)
        self.assertNotIn("delay(", body)
        self.assertNotIn("batteryTelemetryTick", self.ino)


class FtpHeaderContracts(unittest.TestCase):
    def test_cue_map_reloads_after_ftp_upload(self):
        # A pushed /cues.json must take effect without a reboot: ftp.h flags a
        # reload on FTP_UPLOAD_START (the library skips the completion callback
        # for 0 ms transfers) and the loop runs cuesLoad() once the SD bus is free.
        ftp = read_source("ftp.h")
        self.assertIn("setTransferCallback", ftp)
        self.assertIn("FTP_UPLOAD_START", ftp)
        self.assertIn("cuesReloadPending = true", ftp)
        self.assertIn("CUES_RELOAD_QUIET_MS", ftp)
        ino = read_source("radius_receiver.ino")
        self.assertIn("ftpCuesReloadDue() && !sdBusy", ino)


class AudioHeaderContracts(unittest.TestCase):
    def setUp(self):
        self.audio = read_source("audio.h")

    def test_audio_looping_set_after_audio_play(self):
        body = function_body(self.audio, "void audioLoop(")
        self.assertIn("audioPlay(", body)
        self.assertIn("_audioLooping = true", body)
        self.assertLess(
            body.index("audioPlay("),
            body.index("_audioLooping = true"),
            "audioPlay() resets _audioLooping to false — the flag must be "
            "set after the call or loop commands play once and stop",
        )

    def test_delay_after_stop_playing_before_new_file(self):
        # VS1053 needs time to flush before the next file header.
        self.assertRegex(self.audio, r"stopPlaying\(\);\s*\n\s*delay\(")

    def test_no_bare_soft_reset(self):
        # Adafruit softReset() is only SM_RESET + delay: the chip's
        # SCI_CLOCKF resets to 1.0x, at which the VS1053 cannot decode —
        # playback streams silently while playingMusic stays true, and a
        # manual sciWrite(CLOCKF) straight after can be dropped while DREQ
        # is low. Always use the library's full reset() (softReset +
        # settle + CLOCKF restore), paired with a volume cache
        # invalidation because reset() sets chip volume to 40/40.
        self.assertNotIn(
            "_musicMaker.softReset()", self.audio,
            "bare softReset() — use _musicMaker.reset(), which restores "
            "SCI_CLOCKF; without it playback is silent",
        )
        for pos in re.finditer(r"_musicMaker\.reset\(\)", self.audio):
            window = self.audio[pos.end():pos.end() + 300]
            self.assertIn(
                "_lastAppliedVolume = 255", window,
                "reset() without volume cache invalidation — next "
                "_applyVolume at the cached value skips the SCI_VOL rewrite",
            )

    def test_chip_mute_always_invalidates_volume_cache(self):
        # A bare hard mute leaves _lastAppliedVolume claiming the old
        # volume, so the next _applyVolume() at the same value skips the
        # unmute — playback proceeds (statuses sent) but is silent. All hard
        # mutes must go through _muteChip(), which invalidates the cache.
        self.assertIn("_muteChip", self.audio)
        mute_body = function_body(self.audio, "static void _muteChip()")
        self.assertIn("VS1053_MAX_SAFE_ATTENUATION", mute_body)
        self.assertIn("_lastAppliedVolume = 255", mute_body)

    def test_no_analog_powerdown_volume_writes(self):
        # setVolume(254, 254) (SCI_VOL ~0xFEFE) is the VS1053's ANALOG
        # POWERDOWN command — the analog stage can stay dead until a full
        # reset. The old boot beep's internal reset() was accidentally
        # rescuing the chip from this; with the beep removed, a 254 write
        # means permanent silence. Attenuation must be clamped to
        # VS1053_MAX_SAFE_ATTENUATION (250).
        self.assertNotIn("_musicMaker.setVolume(254", self.audio)
        self.assertIn("VS1053_MAX_SAFE_ATTENUATION 250", self.audio)
        body = function_body(self.audio, "static void _applyVolume(")
        self.assertIn("VS1053_MAX_SAFE_ATTENUATION", body,
                      "_applyVolume must clamp — volume 0 maps to 254 "
                      "otherwise, entering analog powerdown from the UI")

    def test_no_sci_write_after_sinetest_in_test_tone(self):
        # sciWrite() in the Adafruit VS1053 library does NOT gate on DREQ.
        # After sineTest() the chip is leaving SM_TEST with DREQ still low /
        # transitioning, so any setVolume()/sciWrite() issued before DREQ goes
        # high can be dropped or corrupt SCI state — silencing ALL later
        # playback until a power cycle (the original test-tone regression).
        # The runtime test tone must end on sineTest() with no volume/SCI write
        # after it. audioBootTest() may write volume BEFORE sineTest() (safe:
        # sineTest's internal reset() overrides it), which is why this pins the
        # runtime path only. If a future version must set volume here, it has
        # to poll MM_DREQ_PIN high first — and update this test to require that
        # guard, rather than deleting it.
        body = function_body(self.audio, "void audioTestTone(")
        self.assertIn("sineTest(", body)
        after = body[body.index("sineTest("):]
        for hazard in ("setVolume(", "sciWrite(", "_applyVolume(",
                       "audioSetVolume(", "_muteChip("):
            self.assertNotIn(
                hazard, after,
                f"{hazard} after sineTest() in audioTestTone() — DREQ may be "
                f"low; this SCI write can silence the chip until power cycle",
            )


class FxHeaderContracts(unittest.TestCase):
    """Hardware FX (fx.h) must obey the same VS1053 hazards audio.h does."""

    def setUp(self):
        self.fx = read_source("fx.h")
        self.audio = read_source("audio.h")
        self.ino = read_source("radius_receiver.ino")

    def test_no_analog_powerdown_writes(self):
        self.assertNotIn("setVolume(254", self.fx)
        body = function_body(self.fx, "static void _fxWriteVolumeImpl(")
        self.assertIn("VS1053_MAX_SAFE_ATTENUATION", body)

    def test_every_sci_write_is_settle_gated(self):
        # Adafruit sciWrite() does not wait for DREQ; right after a reset /
        # sineTest a write while DREQ is low can be dropped and corrupt chip
        # state. fx.h requires DREQ during a settle window after any reset.
        # It must NOT require DREQ during normal playback: DREQ is low there
        # because the FIFO is full, and gating on it dropped nearly every
        # tremolo write (4.21 bug).
        ready = function_body(self.fx, "static bool _fxSciReady(")
        ready = ready[:ready.index("\n}\n") + 3]
        self.assertIn("_fxSciHoldUntil", ready)
        self.assertIn("_fxDreqHigh()", ready)
        regs = function_body(self.fx, "static void _fxApplyRegisters(")
        self.assertLess(regs.index("_fxSciReady()"), regs.index("sciWrite("))
        vol = function_body(self.fx, "static void _fxWriteVolumeImpl(")
        self.assertLess(vol.index("_fxSciReady()"), vol.index("setVolume("))
        reset = function_body(self.fx, "static void _fxOnChipReset(")
        reset = reset[:reset.index("\n}\n") + 3]
        self.assertIn("_fxSciHoldUntil = millis() + FX_SCI_SETTLE_MS", reset)

    def test_varispeed_is_settle_gated_and_clamped(self):
        body = function_body(self.fx, "static void _fxApplyRate(")
        body = body[:body.index("\n}\n") + 3]
        self.assertLess(body.index("_fxSciReady()"), body.index("sciWrite("))
        self.assertIn("FX_RATE_MAX_HZ", body)   # SCI_AUDATA is 16-bit
        self.assertIn("& 0xFFFEUL) | ch", body)  # keep the stereo flag bit
        self.assertIn("#define FX_RATE_MAX_HZ   65534UL", self.fx)

    def test_track_start_reapplies_varispeed(self):
        # The chip reloads the WAV header rate on every start/loop restart;
        # audio.h must notify fx.h so the speed is restored at once.
        self.assertEqual(self.audio.count("if (_audioTrackStartHook) _audioTrackStartHook();"), 2)
        self.assertIn("_audioTrackStartHook = _fxOnTrackStart;", self.fx)

    def test_reset_hook_writes_nothing(self):
        # Called right after reset()/sineTest() — DREQ may still be low.
        body = function_body(self.fx, "static void _fxOnChipReset(")
        body = body[:body.index("\n}\n") + 3]  # this function only
        for hazard in ("sciWrite(", "setVolume(", "sciRead("):
            self.assertNotIn(hazard, body)

    def test_audio_volume_writes_bypass_fx_cache(self):
        # audio.h mutes behind fx.h's last-written cache; its unmute must be
        # forced or playback stays silent (4.19 failure class).
        self.assertIn("_fxWriteVolumeImpl(baseAtten, true)", self.fx)

    def test_fx_never_unmutes_a_muted_chip(self):
        body = function_body(self.fx, "void fxUpdate(")
        self.assertIn("_lastAppliedVolume != 255", body)

    def test_earspeaker_keeps_native_spi_mode(self):
        body = function_body(self.fx, "static void _fxApplyRegisters(")
        self.assertIn("VS1053_MODE_SM_SDINEW", body)

    def test_audio_resets_notify_fx(self):
        cancel = function_body(self.audio, "static void _cancelPlayback(")
        self.assertIn("_audioResetHook", cancel)
        tone = function_body(self.audio, "void audioTestTone(")
        self.assertIn("_audioResetHook", tone)

    def test_sketch_wires_fx(self):
        self.assertIn('#include "fx.h"', self.ino)
        self.assertRegex(self.ino, r"audioInit\(\);\s*\n\s*fxInit\(\);")
        self.assertIn("fxUpdate();", self.ino)


if __name__ == "__main__":
    unittest.main()
