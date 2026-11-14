#!/usr/bin/env python3
"""WAV recordings against a reference, each resampled to 48 kHz and aligned by cross-correlation
(the offset found at 5 s, then followed a second at a time within 50 ms), then each second's
waveform correlation and level difference (dB), and the median difference by third-octave band.

    tools/oracle/soundcmp.py REF.wav OTHER.wav [OTHER.wav ...]

Needs numpy and scipy. Seconds of silence in the reference are skipped."""
import sys, wave, numpy as np
from fractions import Fraction
from scipy.signal import resample_poly, correlate, welch
R = 48000
def load(p):
    w = wave.open(p); n = w.getnframes(); r = w.getframerate()
    x = np.frombuffer(w.readframes(n), '<i2').reshape(-1, 2).astype(np.float64) / 32768
    if r != R:
        f = Fraction(R, r).limit_denominator(2000)
        x = resample_poly(x, f.numerator, f.denominator, axis=0)
    return x
def lag(a, b, start, n, maxlag, centre=0):
    """the shift of b against a (samples) that best matches a[start:start+n], within maxlag of centre"""
    seg = a[start:start + n, 0] + a[start:start + n, 1]
    lo = max(0, start + centre - maxlag); win = b[lo:start + centre + n + maxlag, 0] + b[lo:start + centre + n + maxlag, 1]
    c = correlate(win, seg, mode='valid', method='fft')
    k = int(np.argmax(c)); return lo + k - start, c[k] / (np.linalg.norm(seg) * np.linalg.norm(win[k:k + n]) + 1e-12)
def bands(x):
    f, p = welch(x[:, 0] + x[:, 1], R, nperseg=4096)
    edges = [25 * 2 ** (i / 3) for i in range(31)]
    return np.array([10 * np.log10(p[(f >= edges[i]) & (f < edges[i + 1])].mean() + 1e-20) if ((f >= edges[i]) & (f < edges[i + 1])).any() else np.nan for i in range(30)]), edges
ref = load(sys.argv[1])
for p in sys.argv[2:]:
    x = load(p)
    d0, _ = lag(ref, x, R * 5, R * 5, R)
    print('==', p.split('/')[-1], 'against', sys.argv[1].split('/')[-1], 'offset at 5 s: %+d samples' % d0)
    rows = []; prev = d0
    n = min(len(ref), len(x)) // R - 1
    for s in range(n):
        a = ref[s * R:(s + 1) * R]
        if np.sqrt((a ** 2).mean()) < 1e-3: continue
        d, c = lag(ref, x, s * R, R, 2400, prev)
        prev = d
        if s * R + d < 0: continue
        b = x[s * R + d:(s + 1) * R + d]
        if len(b) < R or np.sqrt((b ** 2).mean()) < 1e-6: continue
        lv = 20 * np.log10(np.sqrt((b ** 2).mean()) / np.sqrt((a ** 2).mean()))
        ba, edges = bands(a); bb, _ = bands(b)
        m = np.isfinite(ba) & np.isfinite(bb) & (ba > np.nanmax(ba) - 50)
        rows.append((s, d, c, lv, np.abs(bb - ba)[m].mean() if m.any() else 0.0, bb - ba))
    for s, d, c, lv, sd, _ in rows[::5]:
        print('  %3d s  shift %+5d  corr %.3f  level %+5.2f dB  spectrum |diff| %.2f dB' % (s, d, c, lv, sd))
    C = np.array([r[2] for r in rows]); L = np.array([r[3] for r in rows]); SD = np.array([r[4] for r in rows])
    print('  all %d s: corr median %.3f (min %.3f); level median %+.2f dB; spectrum |diff| median %.2f dB' % (len(rows), np.median(C), C.min(), np.median(L), np.median(SD)))
    BD = np.nanmedian(np.array([r[5] for r in rows]), axis=0)
    print('  by band (Hz: dB, median):', ' '.join('%d:%+.1f' % (edges[i], BD[i]) for i in range(3, 30, 3)))
