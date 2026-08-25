#!/usr/bin/env python3
"""
Embeds all 4 music tracks into C arrays (22050Hz Mono 16-bit PCM) for 100% reliable in-memory playback.
"""

import os
import wave
import struct

def wav_to_c_array(wav_path, var_name):
    if not os.path.exists(wav_path):
        print(f"Warning: {wav_path} not found!")
        return f"static const int16_t {var_name}_pcm[1] = {{0}};\n#define {var_name.upper()}_LEN 0\n"

    with wave.open(wav_path, 'rb') as wf:
        nchannels = wf.getnchannels()
        sampwidth = wf.getsampwidth()
        framerate = wf.getframerate()
        nframes = wf.getnframes()
        raw = wf.readframes(nframes)

    samples = []
    if sampwidth == 2: # 16-bit
        count = len(raw) // 2
        fmt = f"<{count}h"
        unpacked = struct.unpack(fmt, raw)
        if nchannels == 2:
            # Downmix to mono
            samples = [(unpacked[i] + unpacked[i+1]) // 2 for i in range(0, len(unpacked), 2)]
        else:
            samples = list(unpacked)
    elif sampwidth == 1:
        if nchannels == 2:
            samples = [((raw[i] - 128) * 256 + (raw[i+1] - 128) * 256) // 2 for i in range(0, len(raw), 2)]
        else:
            samples = [(b - 128) * 256 for b in raw]

    # If framerate is 44100, resample to 22050 by taking every 2nd sample
    if framerate == 44100:
        samples = samples[::2]

    lines = []
    lines.append(f"#define {var_name.upper()}_LEN {len(samples)}")
    lines.append(f"static const int16_t {var_name}_pcm[{len(samples)}] = {{")
    for i in range(0, len(samples), 16):
        chunk = samples[i:i+16]
        c_str = ", ".join(f"{s}" for s in chunk)
        lines.append(f"    {c_str},")
    lines.append("};\n")
    return "\n".join(lines)

def main():
    base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    assets_dir = os.path.join(base_dir, "assets")
    out_header = os.path.join(base_dir, "src", "systems", "embedded_music.h")

    music_files = [
        ("Track02_Menu.wav", "s_music_menu"),
        ("Track03_Regular.wav", "s_music_regular"),
        ("Track04_Boss.wav", "s_music_boss"),
        ("Track05_LastBoss.wav", "s_music_lastboss"),
    ]

    print("Generating embedded music header...")
    with open(out_header, "w") as out:
        out.write("#ifndef EMBEDDED_MUSIC_H\n#define EMBEDDED_MUSIC_H\n\n#include <stdint.h>\n\n")
        for fname, var_name in music_files:
            fpath = os.path.join(assets_dir, fname)
            print(f"  Embedding {fname} -> {var_name}...")
            c_code = wav_to_c_array(fpath, var_name)
            out.write(c_code + "\n")
        out.write("#endif /* EMBEDDED_MUSIC_H */\n")

    print(f"Generated: {out_header} ({os.path.getsize(out_header)/1024/1024:.2f} MB)")

if __name__ == "__main__":
    main()
