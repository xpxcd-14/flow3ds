#!/usr/bin/env python3
import array
import glob
import os
import sys
import wave

LEAD_THRESHOLD = 0.02   
TAIL_THRESHOLD = 0.005  
LEAD_KEEP_MS = 2        
TAIL_KEEP_MS = 15       
FADE_OUT_MS = 30
TARGET_PEAK = 0.90


def process(src, dst):
    with wave.open(src, "rb") as w:
        ch, width, rate, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(n)
    if width != 2:
        raise SystemExit(f"{src}: PCM 16 bits only")
    s = array.array("h")
    s.frombytes(raw)
    if ch > 1:  
        s = array.array("h", [sum(s[i:i + ch]) // ch for i in range(0, len(s), ch)])
    peak = max(abs(x) for x in s) or 1
    first = next((i for i, x in enumerate(s) if abs(x) > peak * LEAD_THRESHOLD), 0)
    last = len(s) - 1 - next((i for i, x in enumerate(reversed(s)) if abs(x) > peak * TAIL_THRESHOLD), 0)
    start = max(0, first - rate * LEAD_KEEP_MS // 1000)
    end = min(len(s), last + 1 + rate * TAIL_KEEP_MS // 1000)
    s = s[start:end]
    gain = TARGET_PEAK * 32767 / peak
    out = array.array("h", [max(-32768, min(32767, int(x * gain))) for x in s])
    fade = min(len(out), rate * FADE_OUT_MS // 1000)
    for i in range(fade):
        out[len(out) - 1 - i] = int(out[len(out) - 1 - i] * (i / fade))
    with wave.open(dst, "wb") as o:
        o.setnchannels(1)
        o.setsampwidth(2)
        o.setframerate(rate)
        o.writeframes(out.tobytes())
    return n / rate, len(out) / rate, (first - start) / rate


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    src_dir = os.path.join(root, "tools", "sounds_src")
    dst_dir = os.path.join(root, "romfs", "sounds")
    os.makedirs(dst_dir, exist_ok=True)
    for src in sorted(glob.glob(os.path.join(src_dir, "*.wav"))):
        name = os.path.basename(src)
        before, after, lead = process(src, os.path.join(dst_dir, name))
        print(f"{name:12s} {before*1000:6.0f} ms -> {after*1000:6.0f} ms")


if __name__ == "__main__":
    sys.exit(main())
