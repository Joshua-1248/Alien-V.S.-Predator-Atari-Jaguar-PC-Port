#!/usr/bin/env python3
"""Check production multiplayer and FullSynth C compile commands for implicit
128-bit integer narrowing. Usage: ninja -C BUILD -t compdb > compile.json;
python3 audit_actor_mask_narrowing.py compile.json (Clang build required).
Explicit casts, non-mask array bounds and runtime behavior require review.
"""
import argparse
import concurrent.futures
import json
import re
import shlex
import subprocess
from pathlib import Path

# Clang prints typedef sugar and/or the canonical integer type.
NARROW = re.compile(r"implicit conversion loses integer precision:.*(?:__int128|__uint128_t|AvpMpActorMask).* to ")

def check(entry):
    args = shlex.split(entry['command']) if 'command' in entry else entry['arguments'][:]
    clean = []
    i = 0
    while i < len(args):
        if args[i] in ('-o', '-MT', '-MF', '-MQ'):
            i += 2
            continue
        if args[i] not in ('-c', '-MD', '-MMD', '-MP'):
            clean.append(args[i])
        i += 1
    clean += ['-fsyntax-only', '-Wimplicit-int-conversion', '-Wno-error=implicit-int-conversion', '-fno-color-diagnostics']
    run = subprocess.run(clean, cwd=entry['directory'], text=True, capture_output=True)
    matches = [line for line in run.stderr.splitlines() if NARROW.search(line)]
    return entry['file'], run.returncode, matches, run.stderr if run.returncode else ''

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('compdb', type=Path)
    opts = ap.parse_args()
    entries = json.loads(opts.compdb.read_text())
    selected = {}
    for entry in entries:
        file = entry.get('file', '').replace('\\', '/')
        output = entry.get('output', '').replace('\\', '/')
        if (('/new/multiplayer/' in file and '/tests/' not in file and 'avp_local_multiplayer.dir/' in output) or
                (file.endswith('/new/jaguar/host/fullsynth_host.c') and 'avp_pc.dir/' in output)) and file.endswith('.c'):
            selected[file] = entry
    if not selected or not any(p.endswith('/local_mp_walktest.c') for p in selected) or not any(p.endswith('/fullsynth_host.c') for p in selected):
        ap.error('production multiplayer/FullSynth compile commands not found; use Ninja compdb from enabled Clang build')
    # Require coverage of all source files in the staged multiplayer directory.
    mp_dir = Path(next(p for p in selected if p.endswith('/local_mp_walktest.c'))).parent
    missing = set(map(str, mp_dir.glob('*.c'))) - selected.keys()
    if missing:
        ap.error('missing production compile commands: ' + ', '.join(sorted(missing)))
    compiler = shlex.split(next(iter(selected.values()))['command'])[0]
    # Check compiler and diagnostic behavior rather than silently passing on a
    # toolchain that does not report the bug this guard was written to catch.
    probe = subprocess.run([compiler, '-x', 'c', '-fsyntax-only', '-Wimplicit-int-conversion', '-'],
        input='typedef __uint128_t AvpMpActorMask; unsigned f(AvpMpActorMask m){return m;}\nunsigned long g(AvpMpActorMask m){return m;}\nint h(AvpMpActorMask m){return !!m;}\n', text=True, capture_output=True)
    if probe.returncode or sum(bool(NARROW.search(line)) for line in probe.stderr.splitlines()) != 2:
        ap.error('Clang narrowing negative controls not detected')
    print('PASS: negative controls detected both 128-to-32 and 128-to-64 narrowing; boolean use accepted')
    failures = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        for file, status, matches, errors in pool.map(check, selected.values()):
            print(f'{"FAIL" if status or matches else "PASS"}: {Path(file).name}')
            if status or matches:
                failures += 1
                print('\n'.join(matches) + '\n' + errors)
    print(f'{len(selected)} production translation units; {failures} failed')
    return bool(failures)

if __name__ == '__main__':
    raise SystemExit(main())
