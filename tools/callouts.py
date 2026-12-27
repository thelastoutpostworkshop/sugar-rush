"""Repack dry Sound announcements for the JC speaker.

The firmware includes callouts.h (cascades) and cheers.h (encouragement
and victory). Regenerating either needs ffmpeg and the matching original
WAV. Use --cheers to select the second recording and its edit points.
"""
import argparse
from array import array
from pathlib import Path
import subprocess
import sys


def pack(source, target, cheers=False):
    pcm = array("h")
    pcm.frombytes(subprocess.check_output([
        "ffmpeg", "-v", "error", "-i", source, "-t", "6", "-ac", "1",
        "-af", "highpass=f=90", "-ar", "24000", "-f", "s16le", "-"
    ]))
    if sys.byteorder != "little":
        pcm.byteswap()
    cuts = (("sweet", 70, 935), ("amazing", 1910, 2850), ("storm", 3820, 5300))
    if cheers:
        cuts = (("encourage", 240, 1530), ("victory", 2720, 3970))
    with target.open("w", encoding="ascii", newline="\n") as out:
        out.write("// Sugar Rush spoken rewards, generated with Sound.\n")
        out.write("// Mono PCM, 24 kHz. Trims and gain in tools/callouts.py.\n")
        out.write("#pragma once\n#include <stdint.h>\nnamespace Callouts {\n")
        for name, start, end in cuts:
            segment = pcm[start*24:end*24]
            if len(segment) != (end-start)*24 or not any(segment):
                raise ValueError(f"Missing voice for {name}")
            gain = 5580 / max(map(abs, segment))
            values = [round(v * gain * min(i, len(segment)-i-1, 240) / 240)
                      for i, v in enumerate(segment)]
            out.write(f"constexpr int16_t {name}[] = {{\n")
            for i in range(0, len(values), 20):
                out.write("  " + ",".join(map(str, values[i:i+20])) + ",\n")
            out.write("};\n")
        out.write("}  // namespace Callouts\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wav", type=Path)
    parser.add_argument("--cheers", action="store_true")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    output = args.output or Path("cheers.h" if args.cheers else "callouts.h")
    pack(args.wav, output, args.cheers)
