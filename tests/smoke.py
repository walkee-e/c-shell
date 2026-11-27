#!/usr/bin/env python3
"""Exercise the built shell in isolated directories with a disposable history."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

BINARY = str(Path(sys.argv.pop(1) if len(sys.argv) > 1 else 'bin/c-shell').resolve())
ANSI = re.compile(r'\x1b\[[0-9;]*m')


class ShellTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.cwd = Path(self.temp.name).resolve()
        self.history = self.cwd / 'history'
        self.env = dict(os.environ, C_SHELL_HISTORY=str(self.history))

    def shell(self, commands):
        result = subprocess.run([BINARY], input=commands, text=True,
                                capture_output=True, cwd=self.cwd,
                                env=self.env, timeout=10)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn('Sanitizer', result.stderr)
        return ANSI.sub('', result.stdout), result.stderr

    def test_external_and_sequential_commands(self):
        out, _ = self.shell('echo first; echo second\nexit\n')
        self.assertEqual(out, 'first\nsecond\n')

    def test_argument_order(self):
        out, _ = self.shell('printf %s,%s,%s a -b c\nexit\n')
        self.assertEqual(out, 'a,-b,c')

    def test_redirect_append_and_input(self):
        out, _ = self.shell('echo first > result\necho second >> result\ncat < result\nexit\n')
        self.assertEqual(out, 'first\nsecond\n')
        self.assertEqual((self.cwd / 'result').read_text(), out)

    def test_builtin_redirect_restores_stdout(self):
        (self.cwd / 'marker').touch()
        out, _ = self.shell('reveal > listing\necho restored\nexit\n')
        self.assertEqual(out, 'restored\n')
        self.assertIn('marker', (self.cwd / 'listing').read_text())

    def test_pipeline_larger_than_pipe_buffer(self):
        out, _ = self.shell('seq 1 100000 | cat | wc -l\nexit\n')
        self.assertEqual(out.strip(), '100000')

    def test_pipeline_redirection(self):
        out, _ = self.shell('echo first | cat >> result\ncat < result | tr a-z A-Z\nexit\n')
        self.assertEqual(out, 'FIRST\n')

    def test_builtin_in_pipeline(self):
        (self.cwd / 'marker').touch()
        out, _ = self.shell('reveal | grep marker\nexit\n')
        self.assertEqual(out, 'marker\n')

    def test_hop_home_and_previous(self):
        (self.cwd / 'child').mkdir()
        out, _ = self.shell('hop child\nhop -\nhop child\nhop ~\npwd\nexit\n')
        self.assertEqual(out.splitlines(), [str(self.cwd / 'child'), str(self.cwd),
                                          str(self.cwd / 'child'), str(self.cwd), str(self.cwd)])

    def test_seek_and_reveal(self):
        (self.cwd / 'child').mkdir()
        (self.cwd / 'child' / 'needle.txt').write_text('payload\n')
        out, _ = self.shell('seek -f needle .\nreveal child\nexit\n')
        self.assertEqual(out.splitlines(), ['./child/needle.txt', 'needle.txt'])

    def test_history_persistence_dedup_replay_purge(self):
        self.shell('echo remembered\necho remembered\nexit\n')
        self.assertEqual(self.history.read_text(), 'echo remembered\n')
        out, _ = self.shell('log\nlog execute 1\nlog purge\nlog\nexit\n')
        self.assertEqual(out, 'echo remembered\nremembered\n')
        self.assertEqual(self.history.read_text(), '')

    def test_history_limit(self):
        self.shell(''.join(f'echo item{i}\n' for i in range(20)) + 'exit\n')
        self.assertEqual(len(self.history.read_text().splitlines()), 15)
        self.assertEqual(self.history.read_text().splitlines()[0], 'echo item5')

    def test_eof_and_final_line_without_newline(self):
        out, _ = self.shell('echo final')
        self.assertEqual(out, 'final\n')
        self.assertEqual(self.shell('')[0], '')

    def test_redirect_failure_and_invalid_commands_recover(self):
        out, err = self.shell('echo fail > /missing-c-shell-directory/file\n'
                              'not_a_real_shell_command\necho alive\nexit\n')
        self.assertEqual(out, 'alive\n')
        self.assertIn('not_a_real_shell_command', err)

    def test_background_completion(self):
        out, _ = self.shell('sleep 0.05 &\nsleep 0.15\nactivities\nexit\n')
        self.assertRegex(out, r'^\d+\n')
        self.assertIn('exited normally', out)
        self.assertIn('No Running Processes', out)

    @unittest.skipUnless(sys.platform.startswith('linux'), 'Linux /proc feature')
    def test_proclore_and_missing_pid(self):
        out, _ = self.shell('proclore\nproclore 99999999\nexit\n')
        self.assertIn('process status', out)
        self.assertIn('executable path:', out)
        self.assertIn('Invalid p_id', out)


if __name__ == '__main__':
    unittest.main(verbosity=2)
