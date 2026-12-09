"""ftp_upload resumes with APPE after a mid-file abort (Radius 552 short writes)."""
import contextlib
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import artnet  # noqa: E402


class _FakeRemote:
    """In-memory FTP target that aborts a transfer after `fail_after` bytes."""

    def __init__(self, fail_plan):
        self.files = {}
        self.fail_plan = list(fail_plan)  # bytes accepted per session before abort; None = no abort
        self.commands = []

    def session(self, *args, **kwargs):
        remote = self

        class _Ftp:
            def storbinary(self, cmd, fp, callback=None, blocksize=8192):
                remote.commands.append(cmd.split()[0])
                verb, path = cmd.split(" ", 1)
                if verb == "STOR":
                    remote.files[path] = b""
                limit = remote.fail_plan.pop(0) if remote.fail_plan else None
                accepted = 0
                while True:
                    block = fp.read(blocksize)
                    if not block:
                        break
                    if limit is not None and accepted + len(block) > limit:
                        remote.files[path] += block[: limit - accepted]
                        raise BrokenPipeError(32, "Broken pipe")
                    remote.files[path] += block
                    accepted += len(block)
                    if callback:
                        callback(block)
                return "226 ok"

            def voidcmd(self, cmd):
                return "200 ok"

            def size(self, path):
                return len(remote.files.get(path, b""))

        @contextlib.contextmanager
        def _cm():
            yield _Ftp()

        return _cm()


class FtpUploadResumeTests(unittest.TestCase):
    def setUp(self):
        self._orig_session = artnet._ftp_session
        self._orig_pause = artnet.FTP_UPLOAD_RETRY_PAUSE
        artnet.FTP_UPLOAD_RETRY_PAUSE = 0
        self.data = bytes(range(256)) * 4000  # 1,024,000 bytes

    def tearDown(self):
        artnet._ftp_session = self._orig_session
        artnet.FTP_UPLOAD_RETRY_PAUSE = self._orig_pause

    def _install(self, fail_plan):
        remote = _FakeRemote(fail_plan)
        artnet._ftp_session = remote.session
        return remote

    def test_clean_upload_uses_single_stor(self):
        remote = self._install([None])
        artnet.ftp_upload("10.0.0.5", "/a.wav", self.data)
        self.assertEqual(remote.files["/a.wav"], self.data)
        self.assertEqual(remote.commands, ["STOR"])

    def test_resumes_with_appe_and_produces_identical_file(self):
        # Abort after ~250 KB three times (the pattern seen on hardware).
        remote = self._install([250_000, 250_000, 250_000, None])
        artnet.ftp_upload("10.0.0.5", "/b.wav", self.data)
        self.assertEqual(remote.files["/b.wav"], self.data)
        self.assertEqual(remote.commands, ["STOR", "APPE", "APPE", "APPE"])

    def test_gives_up_when_no_progress(self):
        remote = self._install([0] * 20)
        with self.assertRaises(BrokenPipeError):
            artnet.ftp_upload("10.0.0.5", "/c.wav", self.data)
        self.assertLessEqual(len(remote.commands), artnet.FTP_UPLOAD_STALLED_ATTEMPTS + 1)

    def test_progress_callback_reports_absolute_bytes(self):
        self._install([300_000, None])
        seen = []
        artnet.ftp_upload("10.0.0.5", "/d.wav", self.data,
                          progress_callback=lambda done, total: seen.append((done, total)))
        self.assertEqual(seen[-1], (len(self.data), len(self.data)))
        self.assertTrue(all(b >= a for (a, _), (b, _) in zip(seen, seen[1:])),
                        "progress must never go backwards across a resume")


if __name__ == "__main__":
    unittest.main()
