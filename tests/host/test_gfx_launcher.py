"""Exercise the real launcher with a fake renderer in an isolated state directory."""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BASH = shutil.which('sh') if os.name != 'nt' else 'C:/Program Files/Git/bin/bash.exe'


@unittest.skipUnless(BASH and Path(BASH).exists(), 'POSIX shell not available')
class LauncherTests(unittest.TestCase):
    def run_demo(self, mode, locked=False, minimal=False):
        with tempfile.TemporaryDirectory(dir=ROOT / 'out/host') as temporary:
            path = Path(temporary)
            launcher = (ROOT / 'packaging/gfx/run.sh').read_text()
            launcher = launcher.replace('lock=/tmp/cicfw-gfx.lock', 'lock="$dir/state.lock"')
            launcher = launcher.replace('owner=/tmp/cicfw-gfx.owner', 'owner="$dir/state.owner"')
            launcher = launcher.replace('log=/tmp/cicfw-gfx.log', 'log="$dir/test.log"')
            if mode == 'signal':
                # Inject the signal precisely between spawn and recording $!.
                launcher = launcher.replace('pid=$!', 'sleep 0.2\nkill -TERM $$\npid=$!')
            (path / 'run.sh').write_text(launcher, newline='\n')
            (path / 'cicfw-gfx').write_text(
                '#!/bin/sh\n'
                'dir=${0%/*}\n'
                'if [ "$1" = --restore ]; then\n'
                ' echo restored >"$dir/restored"; test -f "$2" || exit 1\n'
                ' read child <"$2"; if kill -0 "$child" 2>/dev/null; then exit 1; fi\n'
                ' test "$TEST_MODE" != restorefail || exit 1\n'
                ' rm "$2"; exit 0\n'
                'fi\n'
                'if [ "$TEST_MODE" = collision ]; then exit 1; fi\n'
                'owner=$4\n'
                'echo $$ >"$owner"\n'
                'if [ "$TEST_MODE" = crash ]; then kill -KILL $$; fi\n'
                'if [ "$TEST_MODE" = restorefail ]; then exit 1; fi\n'
                'if [ "$TEST_MODE" = signal ]; then sleep 1; fi\n'
                'rm "$owner"\n'
                'exit 0\n', newline='\n')
            if locked:
                (path / 'state.lock').touch()
            env = dict(os.environ, TEST_MODE=mode)
            command = [BASH, (path / 'run.sh').as_posix(), '1']
            if minimal:
                command = [BASH, '-c', 'dirname() { return 127; }; '
                           'mkdir() { return 127; }; rmdir() { return 127; }; . "$0" "$@"',
                           (path / 'run.sh').as_posix(), '1']
            result = subprocess.run(command, env=env,
                                    capture_output=True, text=True, timeout=15)
            return result.returncode, (path / 'restored').exists(), (path / 'state.lock').exists()

    def test_normal_exit_trusts_renderer_cleanup_and_unlocks(self):
        self.assertEqual(self.run_demo('normal'), (0, False, False))

    def test_qnx_without_dirname_or_directories_in_tmp(self):
        self.assertEqual(self.run_demo('normal', minimal=True), (0, False, False))

    def test_killed_child_still_restores_and_unlocks(self):
        code, restored, locked = self.run_demo('crash')
        self.assertNotEqual(code, 0)
        self.assertTrue(restored)
        self.assertFalse(locked)

    def test_existing_lock_prevents_second_renderer_and_restore(self):
        self.assertEqual(self.run_demo('normal', locked=True), (1, False, True))

    def test_registration_collision_never_restores_or_unregisters_incumbent(self):
        self.assertEqual(self.run_demo('collision'), (1, False, False))

    def test_signal_between_spawn_and_pid_assignment_stops_child_before_restore(self):
        self.assertEqual(self.run_demo('signal'), (143, True, False))

    def test_failed_rescue_keeps_ownership_and_lock_for_manual_recovery(self):
        self.assertEqual(self.run_demo('restorefail'), (1, True, True))


if __name__ == '__main__':
    unittest.main()
