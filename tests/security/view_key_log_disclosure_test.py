#!/usr/bin/env python3
"""Failing tests for secret view-key disclosure through daemon and walletd logs.

These tests exercise the startup paths that accept a view key (or generate
one) and write the info log. They fail while that secret is copied into the
log and while the log file is created so that a different local user can
read it. They pass once the secret value is not written to the log or the
console capture of that log, and the log file is owner-only.

Run:
  python3 tests/security/view_key_log_disclosure_test.py \\
    --daemon /path/to/conceal-daemon \\
    --walletd /path/to/conceal-walletd
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import socket
import stat
import subprocess
import sys
import tempfile
import textwrap
import time
import unittest
from pathlib import Path

# Obvious stand-in. Not a wallet key.
VIEW_KEY_PLACEHOLDER = "VIEW_KEY_PLACEHOLDER"
WALLET_PASSWORD_PLACEHOLDER = "WALLET_PASSWORD_PLACEHOLDER"
OTHER_USER = "logreader"
SECRET_VIEW_LINE = re.compile(r"Secret view key:\s*[0-9a-fA-F]{64}")
SECRET_SPEND_LINE = re.compile(r"Secret spend key:\s*[0-9a-fA-F]{64}")


def _free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def _umask_022() -> None:
    os.umask(0o022)


def _mode(path: Path) -> int:
    return stat.S_IMODE(path.stat().st_mode)


def _other_user_read_status(path: Path, pattern: str) -> int:
    """Return 0 if OTHER_USER cannot read the file, 2 if the pattern matches,
    3 if the file is readable but the pattern does not match, 4 on other errors.

    The helper never prints file contents.
    """
    script = textwrap.dedent(
        """\
        import re, sys
        path, pattern = sys.argv[1], sys.argv[2]
        try:
            data = open(path, "r", errors="replace").read()
        except PermissionError:
            sys.exit(0)
        except OSError as exc:
            if getattr(exc, "errno", None) == 13:
                sys.exit(0)
            sys.exit(4)
        sys.exit(2 if re.search(pattern, data) else 3)
        """
    )
    probe = Path(tempfile.mkdtemp(prefix="vkprobe-"))
    os.chmod(probe, 0o755)
    script_path = probe / "probe.py"
    script_path.write_text(script)
    os.chmod(script_path, 0o755)
    try:
        completed = subprocess.run(
            ["sudo", "-n", "-u", OTHER_USER, sys.executable, str(script_path), str(path), pattern],
            capture_output=True,
            text=True,
        )
    finally:
        shutil.rmtree(probe, ignore_errors=True)
    if completed.returncode not in (0, 2, 3, 4):
        raise AssertionError(
            "could not run the other-user read probe (exit %s)" % completed.returncode
        )
    return completed.returncode


class ViewKeyLogDisclosureTests(unittest.TestCase):
    daemon = ""
    walletd = ""

    def setUp(self) -> None:
        self._dirs = []

    def tearDown(self) -> None:
        for path in self._dirs:
            shutil.rmtree(path, ignore_errors=True)

    def _workspace(self) -> Path:
        parent = Path(tempfile.mkdtemp(prefix="vklog-"))
        os.chmod(parent, 0o755)
        self._dirs.append(parent)
        return parent

    def _assert_owner_only(self, path: Path) -> None:
        mode = _mode(path)
        self.assertEqual(
            mode & 0o077,
            0,
            "log file mode %s grants group or other access" % oct(mode),
        )

    def _assert_other_user_cannot_see(self, path: Path, pattern: str) -> None:
        status = _other_user_read_status(path, pattern)
        self.assertNotEqual(
            status,
            2,
            "a different local user can read the secret from the log",
        )
        self.assertEqual(
            status,
            0,
            "a different local user can read the log file (probe status %s)" % status,
        )

    def _start_daemon(self, args: list[str]) -> tuple[subprocess.Popen, str]:
        proc = subprocess.Popen(
            [self.daemon, *args],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            preexec_fn=_umask_022,
            start_new_session=True,
        )
        return proc, ""

    def _stop_daemon(self, proc: subprocess.Popen) -> str:
        if proc.poll() is None:
            proc.terminate()
        try:
            out, _ = proc.communicate(timeout=8)
        except subprocess.TimeoutExpired:
            proc.kill()
            out, _ = proc.communicate(timeout=5)
        return out or ""

    def _wait_for_startup(self, proc: subprocess.Popen, log_path: Path) -> str:
        deadline = time.time() + 60
        text = ""
        while time.time() < deadline:
            if log_path.exists():
                text = log_path.read_text(errors="replace")
                if "Core rpc server started" in text or "Secret view key" in text:
                    return text
                if proc.poll() is not None:
                    return text
            elif proc.poll() is not None:
                return text
            time.sleep(0.2)
        self.fail("daemon did not finish startup logging within 60s")
        return text

    def test_config_file_view_key_is_not_disclosed_in_daemon_log(self) -> None:
        parent = self._workspace()
        data = parent / "data"
        data.mkdir(mode=0o755)
        config = data / "conceal.conf"
        config.write_text("view-key=%s\n" % VIEW_KEY_PLACEHOLDER)
        os.chmod(config, 0o600)
        log_path = data / "conceal-daemon.log"
        proc, _ = self._start_daemon(
            [
                "--data-dir",
                str(data),
                "--config-file",
                str(config),
                "--log-file",
                "conceal-daemon.log",
                "--rpc-bind-ip",
                "127.0.0.1",
                "--rpc-bind-port",
                str(_free_port()),
                "--p2p-bind-ip",
                "127.0.0.1",
                "--p2p-bind-port",
                str(_free_port()),
                "--no-console",
                "--hide-my-port",
            ]
        )
        try:
            log_text = self._wait_for_startup(proc, log_path)
        finally:
            stdout = self._stop_daemon(proc)

        self.assertTrue(log_path.exists(), "daemon did not create the info log")
        self.assertFalse(
            VIEW_KEY_PLACEHOLDER in log_text,
            "daemon info log contains the configured view key",
        )
        self.assertFalse(
            VIEW_KEY_PLACEHOLDER in stdout,
            "daemon console log contains the configured view key",
        )
        self._assert_owner_only(log_path)
        self.assertEqual(_mode(config) & 0o077, 0)
        self.assertNotEqual(
            _other_user_read_status(config, re.escape(VIEW_KEY_PLACEHOLDER)),
            2,
            "test setup failed: another user can already read the config file",
        )
        self._assert_other_user_cannot_see(log_path, re.escape(VIEW_KEY_PLACEHOLDER))

    def test_command_line_view_key_is_not_disclosed_in_daemon_log(self) -> None:
        parent = self._workspace()
        data = parent / "data"
        log_path = data / "conceal-daemon.log"
        proc, _ = self._start_daemon(
            [
                "--data-dir",
                str(data),
                "--view-key",
                VIEW_KEY_PLACEHOLDER,
                "--log-file",
                "conceal-daemon.log",
                "--rpc-bind-ip",
                "127.0.0.1",
                "--rpc-bind-port",
                str(_free_port()),
                "--p2p-bind-ip",
                "127.0.0.1",
                "--p2p-bind-port",
                str(_free_port()),
                "--no-console",
                "--hide-my-port",
            ]
        )
        try:
            log_text = self._wait_for_startup(proc, log_path)
        finally:
            stdout = self._stop_daemon(proc)

        self.assertTrue(log_path.exists(), "daemon did not create the info log")
        self.assertTrue(data.is_dir(), "daemon did not create the data directory")
        self.assertFalse(
            VIEW_KEY_PLACEHOLDER in log_text,
            "daemon info log contains the view key passed on the command line",
        )
        self.assertFalse(
            VIEW_KEY_PLACEHOLDER in stdout,
            "daemon console log contains the view key passed on the command line",
        )
        self._assert_owner_only(log_path)
        self._assert_other_user_cannot_see(log_path, re.escape(VIEW_KEY_PLACEHOLDER))

    def test_walletd_generate_does_not_log_secret_keys(self) -> None:
        parent = self._workspace()
        data = parent / "data"
        log_path = data / "conceal-walletd.log"
        completed = subprocess.run(
            [
                self.walletd,
                "--data-dir",
                str(data),
                "--generate-container",
                "--container-file",
                str(data / "wallet"),
                "--container-password",
                WALLET_PASSWORD_PLACEHOLDER,
                "--log-file",
                "conceal-walletd.log",
            ],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            preexec_fn=_umask_022,
        )
        self.assertEqual(completed.returncode, 0, "walletd did not generate a container")
        self.assertTrue(log_path.exists(), "walletd did not create the info log")
        log_text = log_path.read_text(errors="replace")
        self.assertFalse(
            SECRET_VIEW_LINE.search(log_text) is not None,
            "walletd info log contains a generated secret view key",
        )
        self.assertFalse(
            SECRET_SPEND_LINE.search(log_text) is not None,
            "walletd info log contains a generated secret spend key",
        )
        self._assert_owner_only(log_path)
        self._assert_other_user_cannot_see(log_path, r"Secret view key:\s*[0-9a-fA-F]{64}")
        self._assert_other_user_cannot_see(log_path, r"Secret spend key:\s*[0-9a-fA-F]{64}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--daemon", default=os.environ.get("CONCEAL_DAEMON", ""))
    parser.add_argument("--walletd", default=os.environ.get("CONCEAL_WALLETD", ""))
    args, remaining = parser.parse_known_args()
    if not args.daemon or not args.walletd:
        parser.error("pass --daemon and --walletd, or set CONCEAL_DAEMON and CONCEAL_WALLETD")
    ViewKeyLogDisclosureTests.daemon = args.daemon
    ViewKeyLogDisclosureTests.walletd = args.walletd
    runner = unittest.main(argv=[sys.argv[0], *remaining], exit=False, verbosity=2)
    sys.exit(0 if runner.result.wasSuccessful() else 1)


if __name__ == "__main__":
    main()
