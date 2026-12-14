#!/usr/bin/env python3
"""DTS-HD Type IV framing (src/player_iec61937.cpp) against FFmpeg's spdif muxer with
dtshd_rate=192000, byte for byte, on EVO Player's vectors (tests/fixtures/dtshd); no console."""
import os
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
folder = root / 'build/tests/dtshd'
folder.mkdir(parents=True, exist_ok=True)
binary = folder / 'dtshd-test'
subprocess.run([os.environ.get('HOST_CXX', 'clang++-18'), '-std=c++20', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-I' + str(root / 'src'),
                str(root / 'tests/test_dtshd.cpp'), str(root / 'src/player_iec61937.cpp'), '-o', str(binary)],
               check=True)
fixtures = root / 'tests/fixtures/dtshd'
failed = 0
for ref in sorted(fixtures.glob('*-t4.ref')):
    stream = fixtures / (ref.name[:-len('-t4.ref')] + '.es')
    run = subprocess.run([str(binary), str(stream), str(ref)], text=True, capture_output=True, timeout=45,
                         env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0', UBSAN_OPTIONS='halt_on_error=1'))
    print(run.stdout, end='')
    if run.returncode:
        print(run.stderr, end='')
        failed += 1
sys.exit(1 if failed else 0)
