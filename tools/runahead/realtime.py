#!/usr/bin/env python3
"""Real-time window test, the release build in its SDL2 window (dummy video, the disk audio driver
consuming the sound at its rate, which paces the game as a sound card does), the attract mode for
FRAMES frames at each run-ahead, the time taken, the processor time, and the sound written against
the headless run's (the same frames, any sample missing or added is a dropout).
usage, tools/runahead/realtime.py FRAMES RA... (the release build, tools/build_linux.sh, or BIN=;
the ROM as the Makefile names it, or ROM=). The SDL2 and SDL3 platforms' driver names are both
set. SDL's disk driver takes the sound about 4.7% faster than a sound card, the same for every
run-ahead. Also the sound queued after each frame (MDRT_SDL_STATS), its median and range, in ms."""
import os, resource, subprocess, sys, time, wave
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
D = os.path.join(ROOT, 'out', 'runahead', 'realtime')
os.makedirs(D, exist_ok=True)
BIN = os.environ.get('BIN', os.path.join(ROOT, 'build', 'linux-x64', 'aliensoldier'))
ROM = os.environ.get('ROM', os.path.join(ROOT, 'Alien Soldier (J) [!].bin'))
FRAMES = int(sys.argv[1]); RAS = [int(a) for a in sys.argv[2:]]
os.chdir(D)
subprocess.run([BIN, '--headless', '--rom', ROM, '--frames', str(FRAMES), '--wav', 'ref.wav'], check=True, stdout=subprocess.DEVNULL)
w = wave.open('ref.wav'); ref = w.readframes(w.getnframes()); w.close()
def frames(b): return [b[i:i + 4] for i in range(0, len(b) - 3, 4)]
R = frames(ref)
for ra in RAS:
    open('settings.ini', 'w').write('general.run_ahead = %d\n' % ra)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='disk', SDL_DISKAUDIOFILE='live%d.raw' % ra,
               SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='disk', SDL_AUDIO_DISK_OUTPUT_FILE='live%d.raw' % ra, MDRT_SDL_STATS='queue%d.txt' % ra)
    before = resource.getrusage(resource.RUSAGE_CHILDREN)
    t = time.monotonic()
    subprocess.run([BIN, '--rom', ROM, '--frames', str(FRAMES)], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    wall = time.monotonic() - t
    after = resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu = after.ru_utime - before.ru_utime + after.ru_stime - before.ru_stime
    L = frames(open('live%d.raw' % ra, 'rb').read())
    # the live sound, the reference's samples in order, any silence the queue's running dry added
    i = j = added = 0
    gaps = []
    while i < len(L) and j < len(R):
        if L[i] == R[j]: i += 1; j += 1; continue
        k = i
        while k < len(L) and L[k] == b'\0\0\0\0' and (k == i or True):
            k += 1
            if k < len(L) and L[k] == R[j]: break
        if k > i and k < len(L) and L[k] == R[j]: gaps.append((j, k - i)); added += k - i; i = k; continue
        break
    print('run-ahead %d: %d frames in %.2f s (%.2f a second; the console %.2f), processor %.1f s (%.0f%% of one core); '
          'sound: %d of %d samples as the headless run, %d dropouts (%d samples of silence added)%s'
          % (ra, FRAMES, wall, FRAMES / wall, 53693175 / 896040, cpu, 100 * cpu / wall, j, len(R), len(gaps), added,
             ' (the live sound ends %d samples early: the window closed with them queued)' % (len(R) - j) if i == len(L) else ' MISMATCH at sample %d' % j))
    print('  dropouts at samples', gaps[:10])
    q = sorted([int(x) for x in open('queue%d.txt' % ra) if x.strip()][60:]) if os.path.exists('queue%d.txt' % ra) else []
    if q:
        ms = lambda v: v * 1000.0 / 48000
        print('  sound queued after a frame: median %.1f ms, p1 %.1f, p99 %.1f, max %.1f (%d frames)' % (ms(q[len(q) // 2]), ms(q[len(q) // 100]), ms(q[len(q) * 99 // 100]), ms(q[-1]), len(q)))
