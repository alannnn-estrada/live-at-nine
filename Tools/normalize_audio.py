"""Normalise the generated WAVs in RawAssets/fal_audio to a consistent loudness.

One-shot SFX and music beds target -20 dB RMS, capped so the peak stays <= 0.89 (-1 dBFS), which also
removes the hard clipping some fal outputs had. Ambient loops (crowd_murmur, rain_loop) are only
peak-capped: their mix level is set in code. Run with the editor closed, then re-import with import_audio.py.
Usage: python Tools/normalize_audio.py [--dry]
"""
import glob
import math
import os
import struct
import sys
import wave

TARGET_DB = -20.0
PEAK_CAP = 0.89
LOOPS = {"crowd_murmur.wav", "rain_loop.wav"}
ROOT = os.path.join(os.path.dirname(__file__), "..", "RawAssets", "fal_audio")


def process(path, dry):
    with wave.open(path) as w:
        params = w.getparams()
        raw = w.readframes(w.getnframes())
    if params.sampwidth != 2:
        print("skip (not 16-bit)", path)
        return
    s = struct.unpack("<%dh" % (len(raw) // 2), raw)
    peak = max(abs(x) for x in s) / 32768.0
    rms = math.sqrt(sum(x * x for x in s) / len(s)) / 32768.0
    if peak == 0 or rms == 0:
        print("skip (silent)", path)
        return
    name = os.path.basename(path)
    gain = PEAK_CAP / peak if name in LOOPS else min(10 ** (TARGET_DB / 20) / rms, PEAK_CAP / peak)
    if name in LOOPS and gain > 1.0:
        gain = 1.0  # never raise the ambience, only tame it
    out = struct.pack("<%dh" % len(s), *[max(-32768, min(32767, int(round(x * gain)))) for x in s])
    print("%-20s gain x%.2f  rms %.1f -> %.1f dB  peak %.2f -> %.2f"
          % (name, gain, 20 * math.log10(rms), 20 * math.log10(rms * gain), peak, min(1.0, peak * gain)))
    if not dry:
        with wave.open(path, "wb") as w:
            w.setparams(params)
            w.writeframes(out)


if __name__ == "__main__":
    dry = "--dry" in sys.argv
    for f in sorted(glob.glob(os.path.join(ROOT, "*.wav")) + glob.glob(os.path.join(ROOT, "music", "*.wav")) + glob.glob(os.path.join(ROOT, "voice", "*.wav"))):
        process(f, dry)
