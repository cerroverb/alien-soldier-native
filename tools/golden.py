#!/usr/bin/env python3
"""Golden runs, the native game headless from power on with scripted input, a line of hashes a
frame (aliensoldier --golden, the frame, work RAM, the VDP's state and the Z80's RAM at the frame's
handshake, the picture, the frame's sound and its samples). `record` keeps a build's runs in
out/golden, with the input scripts they played (out/golden/inputs, the runs go on playing the
same input whatever out/scripts becomes), `check` runs the build again and compares them frame
by frame, so a change (the RAM as native structs, pulseman, the native client) can be shown to
change nothing it was not meant to, everything must match bit for bit.

The runs, the attract loop, a game from the title (game.txt, Start every 600 frames, the pauses
and the game over), every stage (stageN, random play with the player's health held, stage N
picked by holding $FFA204 while the weapon setup is up, as tools/native_sweep.sh), stage 0 run
through (rush0).

`check` also saves a native state in four of the runs, loads it in a new process and plays on
every frame must be the run's own (a state holds everything the game goes on from). And it plays
the window's requests (SAVE at handshake 2000, LOAD at 3000, REWIND held from 4000 to 4150, in
inv0), every frame must be inv0's frame of that number, the load must go back to the save's
frame and the rewind back three frames a frame.

The out/scripts inputs come from tools/hybrid/evidence_all.sh (the menu's Starts, then seeded
random play). tools/native_sweep.sh plays the same runs for longer and checks only that they play
out.

    tools/golden.py record [--force]     (make golden, the runs not yet recorded, --force, all of them)
    tools/golden.py check [--bin GAME]   (make golden-check, another build of the same code against
                                         the recorded runs, make golden-cross, Zig's Clang,
                                         make golden-ubsan, GCC's undefined behaviour sanitizer)
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPTS = os.path.join(ROOT, 'out', 'scripts')
GAME = os.path.join(ROOT, 'build', 'aliensoldier')

HOLD = ['--hold', 'FFA216=0200']


def pick(n):
    """stage n held while the weapon setup is up (mode $74)"""
    return ['--hold-if', 'FFA284=0074:FFA204=%04X' % (2 * n)]


# (name, frames, options), an --input names a script of out/scripts
RUNS = [
    ('attract', 7500, []),
    ('game', 12000, ['--input', 'game.txt']),
    *[('stage%d' % n, 12000, ['--input', 'stage%d.txt' % n] + HOLD + pick(n)) for n in range(25)],
    ('rush0', 30000, ['--input', 'rush0.txt'] + HOLD + pick(0)),
]
# the runs a state is saved in (at the first MainLoop wait from this frame on) and loaded from
STATES = {'game': 4000, 'stage3': 8000, 'rush0': 25000}
# the window's requests, by handshake, in stage0 (the frames all stage0's)
KEYS = ('stage0', 4000, ['2000:SAVE', '2001:', '3000:LOAD', '3001:', '4000:REWIND', '4150:'])
COLUMNS = ['frame', 'work RAM', 'VDP state', 'Z80 RAM', 'picture', 'sound', 'samples']
SAVED = re.compile(r'state saved at frame (\d+)')


def inputs(golden_dir):
    """the runs' input scripts, from out/scripts into golden_dir/inputs (those not there yet)"""
    d = os.path.join(golden_dir, 'inputs')
    os.makedirs(d, exist_ok=True)
    for _, _, opts in RUNS:
        for k, o in enumerate(opts):
            if o != '--input' or os.path.exists(os.path.join(d, opts[k + 1])):
                continue
            name = opts[k + 1]
            if os.path.exists(os.path.join(SCRIPTS, name)):
                shutil.copy(os.path.join(SCRIPTS, name), os.path.join(d, name))
            else:
                sys.exit('no out/scripts/%s (tools/hybrid/evidence_all.sh)' % name)


def run(name, frames, opts, out, input_dir, extra=()):
    """aliensoldier headless into out, returns (name, error or None, the frame a state was saved at)"""
    args = [GAME, '--slowdown', 'on', '--frames', str(frames), '--golden', out, *extra]   # (the runs were recorded with the lag frames)
    for k, o in enumerate(opts):
        args.append(os.path.join(input_dir, o) if k and opts[k - 1] == '--input' else o)
    try:
        r = subprocess.run(args, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                           timeout=frames / 30 + 300)
    except subprocess.TimeoutExpired:
        return name, 'aliensoldier did not finish (a hang)', None
    if r.returncode != 0 or 'not ported' in r.stderr:
        return name, 'aliensoldier failed (%d): %s' % (r.returncode, r.stderr.strip()[-300:]), None
    m = SAVED.search(r.stdout)
    if '--save-state' in extra and not m:
        return name, 'no state saved', None
    return name, None, int(m.group(1)) if m else None


def record(dirname, input_dir, jobs, runs, states=False):
    """the runs into dirname, the longest first (states, also save one in the runs of STATES).
    Returns the frames the states were saved at (by name), or None on a failure."""
    os.makedirs(dirname, exist_ok=True)

    def one(r):
        extra = ['--save-state', '%d:%s' % (STATES[r[0]], os.path.join(dirname, r[0] + '.mdrs'))] \
            if states and r[0] in STATES else []
        return run(r[0], r[1], r[2], os.path.join(dirname, r[0] + '.golden'), input_dir, extra)
    with ThreadPoolExecutor(jobs) as ex:
        results = list(ex.map(one, sorted(runs, key=lambda r: -r[1])))
    bad = [(n, e) for n, e, _ in results if e]
    for n, e in bad:
        print('%s: %s' % (n, e))
    return None if bad else {n: f for n, _, f in results if f is not None}


def lines(path):
    with open(path) as f:
        return [l.split() for l in f]


def differ(want, got):
    """the columns of a line that differ"""
    return ', '.join(COLUMNS[k] for k in range(len(COLUMNS)) if k >= len(want) or k >= len(got) or want[k] != got[k])


def compare(want, got):
    """the first difference of run got from want, frame for frame, or None"""
    a, b = lines(want), lines(got)
    for x, y in zip(a, b):
        if x != y:
            return 'frame %s: %s differ' % (x[0], differ(x, y))
    if len(a) != len(b):
        return '%d frames, the golden run has %d' % (len(b), len(a))
    return None


def by_frame(want, got):
    """run got against want by frame number (got may go back, a state loaded), returns the first
    difference or None, and got's lines"""
    a = {x[0]: x for x in lines(want)}
    b = lines(got)
    for y in b:
        x = a.get(y[0])
        if x is None:
            return 'frame %s: not in the golden run' % y[0], b
        if x != y:
            return 'frame %s: %s differ' % (y[0], differ(x, y)), b
    return None, b


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('action', choices=['record', 'check'])
    ap.add_argument('--dir', default=os.path.join(ROOT, 'out', 'golden'))
    ap.add_argument('--force', action='store_true', help='record over existing golden runs')
    ap.add_argument('--jobs', type=int, default=os.cpu_count() or 4)
    ap.add_argument('--bin', help='check this build (default build/aliensoldier)')
    a = ap.parse_args()
    global GAME
    if a.bin:
        if a.action == 'record':
            sys.exit('golden runs are recorded with build/aliensoldier')
        GAME = os.path.abspath(a.bin)
    if not os.path.exists(GAME):
        sys.exit('no %s (make aliensoldier)' % os.path.relpath(GAME, ROOT))
    golden_inputs = os.path.join(a.dir, 'inputs')
    if a.action == 'record':                              # (without --force, only the runs it has none of)
        if a.force and os.path.isdir(a.dir):
            shutil.rmtree(a.dir)
        inputs(a.dir)
        todo = [r for r in RUNS if not os.path.exists(os.path.join(a.dir, r[0] + '.golden'))]
        ok = record(a.dir, golden_inputs, a.jobs, todo) is not None
        if ok:
            build = subprocess.run(['git', 'describe', '--always', '--dirty'], cwd=ROOT, stdout=subprocess.PIPE, text=True).stdout.strip()
            with open(os.path.join(a.dir, 'BUILD'), 'a') as f:
                f.write('%s: %s\n' % (build, ' '.join(r[0] for r in todo) or 'none'))
        frames = sum(r[1] for r in todo)
        print('golden: %d runs (%d frames) recorded in %s' % (len(todo), frames, os.path.relpath(a.dir, ROOT)) if ok else 'golden: FAILED')
        sys.exit(0 if ok else 1)

    if not os.path.isdir(golden_inputs):
        sys.exit('no golden runs in %s (make golden)' % os.path.relpath(a.dir, ROOT))
    new = a.dir.rstrip('/') + '-new'
    shutil.rmtree(new, ignore_errors=True)
    saved = record(new, golden_inputs, a.jobs, RUNS, states=True)
    if saved is None:
        sys.exit('golden: FAILED')
    bad = 0
    for name, frames, _ in RUNS:
        want = os.path.join(a.dir, name + '.golden')
        if not os.path.exists(want):
            print('%-9s no golden run (make golden)' % name)
            bad += 1
            continue
        d = compare(want, os.path.join(new, name + '.golden'))
        print('%-9s %s' % (name, d or 'identical, %d frames' % frames))
        bad += d is not None
    print('golden: %d of %d runs identical' % (len(RUNS) - bad, len(RUNS)))

    # the states, each loaded in a new process, and the window's requests
    spec = {r[0]: r for r in RUNS}

    def loaded(name):
        r = spec[name]
        return run(name, r[1], r[2], os.path.join(new, name + '.loaded'), golden_inputs,
                   ['--load-state', os.path.join(new, name + '.mdrs')])

    def keys():
        req = os.path.join(new, 'keys.requests')
        with open(req, 'w') as f:
            f.write('\n'.join(KEYS[2]) + '\n')
        r = spec[KEYS[0]]
        return run('keys', KEYS[1], r[2], os.path.join(new, 'keys.golden'), golden_inputs,
                   ['--requests', req, '--state', os.path.join(new, 'keys.mdrs')])
    with ThreadPoolExecutor(a.jobs) as ex:
        results = list(ex.map(loaded, STATES))
        keyed = ex.submit(keys).result()
    sbad = 0
    for name, err, _ in results:
        d, got = err, []
        if not d:
            d, got = by_frame(os.path.join(new, name + '.golden'), os.path.join(new, name + '.loaded'))
            back = [int(y[0]) for y in got[1:2]]
            if not d and back != [saved[name] + 1]:
                d = 'the state loaded goes on from frame %s, saved at %d' % (back, saved[name])
        print('%-9s %s' % (name, d or 'a state saved at frame %d and loaded: the %d frames after it the run\'s own'
                           % (saved[name], len(got) - 1)))
        sbad += d is not None
    print('golden: %d of %d states go on as the run' % (len(STATES) - sbad, len(STATES)))

    _, d, at = keyed
    if not d:
        d, got = by_frame(os.path.join(new, KEYS[0] + '.golden'), os.path.join(new, 'keys.golden'))
    if not d:
        f = [int(y[0]) for y in got]
        steps = [f[k] - f[k - 1] for k in range(1, len(f))]
        loads = [(f[k - 1], f[k]) for k in range(1, len(f)) if steps[k - 1] < -3]
        rewound = steps.count(-3)
        if len(loads) != 1 or at is None or loads[0][1] != at + 1 or rewound < 145:
            d = 'saved at frame %s; went back %s; the rewind stepped back %d frames' % (at, loads, rewound)
        else:
            d = None
            ok = 'SAVE at frame %d, LOAD from frame %d back to %d; REWIND: %d frames stepped back three; every frame inv0\'s' \
                % (at, loads[0][0], loads[0][1], rewound)
    print('%-9s %s' % ('keys', d or ok))
    sys.exit(1 if bad or sbad or d else 0)


if __name__ == '__main__':
    main()
