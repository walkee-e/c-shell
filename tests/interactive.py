#!/usr/bin/env python3
"""Check foreground terminal ownership, Ctrl+Z, bg, fg, and Ctrl+C in a PTY."""
import os
from pathlib import Path
import pty
import re
import select
import signal
import sys
import tempfile
import time

binary = str(Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory() as directory:
    pid, terminal = pty.fork()
    if pid == 0:
        os.chdir(directory)
        os.environ['C_SHELL_HISTORY'] = str(Path(directory) / 'history')
        os.execl(binary, binary)

    def until_prompt():
        output = b''
        deadline = time.monotonic() + 8
        while time.monotonic() < deadline:
            ready, _, _ = select.select([terminal], [], [], 0.2)
            if not ready:
                continue
            output += os.read(terminal, 65536)
            if output.endswith(b'> '):
                return output.decode(errors='replace')
        raise AssertionError('No prompt: ' + output.decode(errors='replace'))

    try:
        until_prompt()
        os.write(terminal, b'sleep 30\n')
        time.sleep(0.2)
        os.write(terminal, b'\x1a')
        until_prompt()
        os.write(terminal, b'activities\n')
        output = until_prompt()
        match = re.search(r'(\d+) : sleep - (?:Stopped|Running)', output)
        assert match, output
        job = match.group(1).encode()
        os.write(terminal, b'bg ' + job + b'\n')
        until_prompt()
        os.write(terminal, b'fg ' + job + b'\n')
        time.sleep(0.2)
        os.write(terminal, b'\x03')
        until_prompt()
        os.write(terminal, b'echo terminal-alive\n')
        output = until_prompt()
        assert '\r\nterminal-alive\r\n' in output, output
        os.write(terminal, b'exit\n')
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline:
            done, status = os.waitpid(pid, os.WNOHANG)
            if done:
                assert os.waitstatus_to_exitcode(status) == 0, status
                break
            time.sleep(0.05)
        else:
            raise AssertionError('Shell did not exit')
        print('Interactive job-control test passed')
    finally:
        os.close(terminal)
        try:
            os.kill(pid, signal.SIGKILL)
            os.waitpid(pid, 0)
        except (ProcessLookupError, ChildProcessError):
            pass
