#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check CI retry behavior with a fake Gradle process and no real waits/builds."""
from pathlib import Path
import json
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]


class GradleRetryTest(unittest.TestCase):
    def run_build(self, statuses):
        with tempfile.TemporaryDirectory(prefix='ci-gradle-') as directory:
            folder = Path(directory)
            shutil.copyfile(ROOT / 'android/ci-gradle.sh', folder / 'ci-gradle.sh')
            (folder / 'statuses.json').write_text(json.dumps(statuses))
            gradle = folder / 'gradlew'
            gradle.write_text('''#!/usr/bin/env python3
import json
from pathlib import Path
import sys
counter=Path('count')
number=int(counter.read_text()) if counter.exists() else 0
counter.write_text(str(number+1))
with Path('arguments.jsonl').open('a') as out:
    out.write(json.dumps(sys.argv[1:])+'\\n')
status=json.loads(Path('statuses.json').read_text())[number]
if status==429:
    print("Could not GET Maven artifact. Received status code 429 from server: Too Many Requests")
    sys.exit(1)
if status:
    print('Compilation or lint failure')
sys.exit(status)
''')
            gradle.chmod(0o755)
            commands = folder / 'bin'
            commands.mkdir()
            sleep = commands / 'sleep'
            sleep.write_text('#!/bin/sh\nprintf "%s\\n" "$1" >> delays\n')
            sleep.chmod(0o755)
            result = subprocess.run(
                ['bash', str(folder / 'ci-gradle.sh'), ':app:assembleDebug', ':app:lintDebug'],
                env={**os.environ, 'PATH': str(commands) + os.pathsep + os.environ['PATH']},
                capture_output=True, text=True, timeout=15)
            calls = [json.loads(line) for line in (folder / 'arguments.jsonl').read_text().splitlines()]
            delays = (folder / 'delays').read_text().splitlines() if (folder / 'delays').exists() else []
            logs = [file.read_text() for file in sorted((folder / 'artifacts/ci-gradle-logs').glob('*.log'))]
            return result.returncode, calls, delays, logs

    def test_recovers_after_throttling_and_keeps_all_attempt_logs(self):
        code, calls, delays, logs = self.run_build([429, 429, 0])
        self.assertEqual(code, 0)
        self.assertEqual(delays, ['15', '30'])
        self.assertEqual(calls, [['--no-daemon', '--console=plain', '--stacktrace',
                                 '-PhypcadeCentralMirror=true',
                                 ':app:assembleDebug', ':app:lintDebug']] * 3)
        self.assertEqual(len(logs), 3)
        self.assertIn('Received status code 429', logs[0])

    def test_stops_after_four_throttled_attempts(self):
        code, calls, delays, logs = self.run_build([429] * 4)
        self.assertEqual(code, 1)
        self.assertEqual(len(calls), 4)
        self.assertEqual(delays, ['15', '30', '60'])
        self.assertEqual(len(logs), 4)

    def test_does_not_retry_compiler_or_lint_errors(self):
        code, calls, delays, logs = self.run_build([7])
        self.assertEqual(code, 7)
        self.assertEqual(len(calls), 1)
        self.assertEqual(delays, [])
        self.assertIn('Compilation or lint failure', logs[0])

    def test_stops_if_retry_exposes_a_different_error(self):
        code, calls, delays, _ = self.run_build([429, 9])
        self.assertEqual(code, 9)
        self.assertEqual(len(calls), 2)
        self.assertEqual(delays, ['15'])


if __name__ == '__main__':
    unittest.main()
