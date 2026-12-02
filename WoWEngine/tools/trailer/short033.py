#!/usr/bin/env python3
"""The v0.3.3 trailer's Short (docs/TRAILER-033.md): about a minute, 1080 x 1920, cut from the long trailer's render.
python3 short033.py [long.mp4] [out.mp4]
Each chosen segment of timeline033.py is taken whole from the long cut (its captions with it), set in the middle of a
1080 x 1920 frame on a blurred copy of itself, and the music laid again under the whole, faded at its ends."""
import os, subprocess, sys
from timeline033 import TL, MUSIC, T

# the segments, by their place in timeline033.TL: the title, the original first and one button, the arena's card
# and battle, a Multiverse earth, the British Isles made again, the state space's number, the war, the link
PICK = [2, 4, 5, 9, 10, 11, 12, 23, 24, 27]


def main():
    long = sys.argv[1] if len(sys.argv) > 1 else f"{T}/WoWEngine-v0.3.3-trailer.mp4"
    out = sys.argv[2] if len(sys.argv) > 2 else f"{T}/WoWEngine-v0.3.3-short.mp4"
    starts, t = [], 0.0
    for s in TL:
        starts.append(t)
        t += s.dur
    # (round 449) each piece cut and set upright on its own, then joined: ten trims of one input at once ran out of memory
    work = f"{T}/short-parts"
    os.makedirs(work, exist_ok=True)
    pieces, total = [], 0.0
    upright = "split[a][b];[a]scale=1080:1920:force_original_aspect_ratio=increase,crop=1080:1920,boxblur=30:3," \
              "eq=brightness=-0.25[bg];[b]scale=1080:-2[fg];[bg][fg]overlay=(W-w)/2:(H-h)/2"
    for k in PICK:
        a, d = starts[k], TL[k].dur
        piece = f"{work}/{k:02d}.mp4"
        subprocess.run(["ffmpeg", "-y", "-v", "error", "-ss", f"{a:.3f}", "-t", f"{d:.3f}", "-i", long, "-an",
                        "-vf", upright, "-c:v", "libx264", "-crf", "18", "-preset", "medium", "-pix_fmt", "yuv420p",
                        "-r", "30", piece], check=True)
        pieces.append(piece)
        total += d
    with open(f"{work}/list.txt", "w") as f:
        f.writelines(f"file '{p}'\n" for p in pieces)
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-f", "concat", "-safe", "0", "-i", f"{work}/list.txt", "-i", MUSIC[0],
                    "-filter_complex", f"[1:a]atrim=0:{total:.3f},afade=t=in:d=0.5,afade=t=out:st={max(0, total - 3):.3f}:d=3,volume=0.9[m]",
                    "-map", "0:v", "-map", "[m]", "-c:v", "copy", "-c:a", "aac", "-b:a", "256k", "-shortest", out], check=True)
    print("wrote", out, f"{total:.1f} s")


if __name__ == "__main__":
    main()
