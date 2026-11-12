"""The oracle's lag frames as the native game counts them (its trace's 'lag' lines), a vertical
blank entered with v_frameReady ($F704) clear, the logic still running. A VBlank capture's record
spanning more than a frame is not one, the logic can end between the frame's start and the
interrupt (788 master clocks in), and the nested VBlank then runs a whole pass.

    python3 tools/hybrid/oracle_lags.py CAPTURE [FROM]"""
import sys, struct
sys.path.insert(0, 'tools/hybrid')
from oracle import open_capture, Record


def lags(path, first=0):
    data = open_capture(path).read(); o = 0; out = set()
    while o + 24 <= len(data):
        size = struct.unpack_from('<6I', data, o)[1]; r = Record(data[o:o + size]); o += size
        if r.pc == 0xA7A and r.time and r.time[2] > first and not r.ram_in[0xF704]:
            out.add(r.time[2])
    return sorted(out)


if __name__ == '__main__':
    print(' '.join(map(str, lags(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 0))))
