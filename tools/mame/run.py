#!/usr/bin/env python3
"""Play the ROM in MAME (the Japanese Mega Drive, megadrij) with a scripted input, headless, and
write a trace, a line a frame with a hash of work RAM at the vertical blank (tools/mame/run.lua),
and screenshots. A second reference beside the oracle (Genesis Plus GX), tools/mame/compare.py
sets a native run's hashes against it.

usage, run.py ROM --out FILE.trace [--frames N] [--script S] [--poke P] [--hold H]
              [--shots DIR --every N]
The script, --poke and --hold are as tools/oracle/run.py's. MAME is /usr/games/mame (MAME=path).
"""
import argparse, os, subprocess, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'oracle'))
from script import parse, PAD_BITS  # noqa, E402

HERE = os.path.dirname(os.path.abspath(__file__))
MAME = os.environ.get('MAME', '/usr/games/mame')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('rom')
    ap.add_argument('--out', required=True)
    ap.add_argument('--frames', type=int, default=600)
    ap.add_argument('--script', default='')
    ap.add_argument('--poke', default='')
    ap.add_argument('--hold', default='')
    ap.add_argument('--shots', default='')
    ap.add_argument('--every', type=int, default=0)
    ap.add_argument('--ramdump', default='', help='work RAM at the last frame (64 KB)')
    ap.add_argument('--ramdir', default='', help='work RAM each frame up to --ramlast, a file a frame (64 KB each)')
    ap.add_argument('--ramlast', type=int, default=0)
    a = ap.parse_args()
    lines = []
    for f, p1, p2 in (parse(a.script) if a.script else []):
        w = [sum(PAD_BITS.get(b, 0) for b in p) for p in (p1, p2)]
        lines.append(f'{f}:{w[0]}|{w[1]}')
    env = dict(os.environ, AS_FRAMES=str(a.frames), AS_TRACE=os.path.abspath(a.out), AS_SCRIPT='\n'.join(lines),
               AS_POKE=a.poke, AS_HOLD=a.hold, AS_EVERY=str(a.every))
    if a.ramdump:
        env['AS_RAMDUMP'] = os.path.abspath(a.ramdump)
    if a.ramdir:
        os.makedirs(a.ramdir, exist_ok=True)
        env['AS_RAMDIR'] = os.path.abspath(a.ramdir)
        env['AS_RAMLAST'] = str(a.ramlast)
    if a.shots:
        os.makedirs(a.shots, exist_ok=True)
        env['AS_SHOTS'] = os.path.abspath(a.shots)
    env.setdefault('XDG_RUNTIME_DIR', tempfile.gettempdir())
    cmd = [MAME, 'megadrij', '-cart', os.path.abspath(a.rom), '-video', 'none', '-sound', 'none', '-nothrottle',
           '-nowindow', '-skip_gameinfo', '-autoboot_script', os.path.join(HERE, 'run.lua'), '-autoboot_delay', '0',
           '-seconds_to_run', str(a.frames // 60 + 5), '-rompath', '/usr/share/games/mame/roms']
    p = subprocess.run(cmd, env=env, cwd=tempfile.gettempdir(), capture_output=True, text=True)
    err = [l for l in p.stderr.splitlines() if 'ALSA' not in l and 'XDG' not in l]
    if err:
        print('\n'.join(err[-5:]), file=sys.stderr)
    n = sum(1 for _ in open(a.out)) if os.path.exists(a.out) else 0
    print(f'{a.out}: {n} frames')


if __name__ == '__main__':
    main()
