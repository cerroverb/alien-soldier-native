#!/usr/bin/env python3
"""The game's own delay at many moments of play, in each run, states at frames in play (mode $10,
the script's buttons held as they were), and from each a press of every button 20 frames on, the
other buttons kept as the script held them, the first frame whose picture differs from the same
run without that press."""
import os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import golden as G
D = os.path.join(G.ROOT, 'out', 'runahead', 'many')
os.makedirs(D, exist_ok=True)
BUTTONS = ['RIGHT', 'LEFT', 'UP', 'DOWN', 'A', 'B', 'C']
def opts(name):
    r = [x for x in G.RUNS if x[0] == name][0][2]
    out = []
    for k, o in enumerate(r): out.append(os.path.join(G.SCRIPTS, o) if k and r[k - 1] == '--input' else o)
    return out
def held(script, f):
    """the script's buttons at frame f"""
    now = ''
    for l in open(script):
        for e in l.split('#')[0].replace(',', '\n').split('\n'):
            if ':' in e and e.split(':')[0].strip().isdigit():
                fr, b = e.split(':', 1)
                if int(fr) <= f: now = b.split('|')[0].strip()
    return now
def pics(args, tag):
    g = os.path.join(D, tag + '.golden')
    subprocess.run([G.GAME, '--headless'] + args + ['--golden', g], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return {int(l.split()[0]): (l.split()[4], l.split()[1]) for l in open(g)}
res = {}
for name, frames in [(a, [int(x) for x in b.split(',')]) for a, b in (s.split(':') for s in sys.argv[1:])]:
    o = opts(name); script = o[o.index('--input') + 1]
    for F in frames:
        st = os.path.join(D, '%s_%d.st' % (name, F))
        base_opts = [x for x in o]
        subprocess.run([G.GAME, '--headless'] + o + ['--frames', str(F + 1), '--save-state', '%d:%s' % (F, st)], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        h = held(script, F)
        P = F + 20
        rest = [x for i, x in enumerate(o) if not (x == '--input' or (i and o[i - 1] == '--input'))]
        def run(tag, press):
            sp = os.path.join(D, tag + '.txt')
            hb = [b for b in h.split('+') if b]
            pb = sorted(set(hb + [press])) if press else hb
            open(sp, 'w').write('0:%s\n%d:%s\n%d:%s\n' % ('+'.join(hb), P, '+'.join(pb), P + 10, '+'.join(hb)))
            return pics(['--load-state', st, '--input', sp, '--frames', str(P + 30)] + rest, tag)
        base = run('%s_%d_none' % (name, F), None)
        line = []
        for b in BUTTONS:
            if b in h.split('+'): line.append('%s held' % b); continue
            p = run('%s_%d_%s' % (name, F, b), b)
            d = [f for f in sorted(p) if f > P and p[f][0] != base.get(f, ('',))[0]]
            r = [f for f in sorted(p) if f > P and p[f][1] != base.get(f, ('', ''))[1]]
            line.append('%s %s' % (b, d[0] - (P + 1) if d else '-'))
            if d: res.setdefault(b, []).append(d[0] - (P + 1))
        print('%-8s %5d (held %-12s): %s' % (name, F, h or 'nothing', ', '.join(line)), flush=True)
print('most per button:', {b: max(v) for b, v in res.items()})
