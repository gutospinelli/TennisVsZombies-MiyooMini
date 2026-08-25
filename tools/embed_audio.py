#!/usr/bin/env python3
"""
Embeds 11 SFX WAVs as 16-bit 22050Hz Mono PCM C arrays for the audio engine.
"""

import os
import wave
import struct

def wav_to_c_array(wav_path, var_name):
    if not os.path.exists(wav_path):
        return f"// {wav_path} not found\nstatic const int16_t {var_name}_pcm[1] = {{0}};\n#define {var_name.upper()}_LEN 0\n"
    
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
    elif sampwidth == 1: # 8-bit unsigned
        if nchannels == 2:
            samples = [((raw[i] - 128) * 256 + (raw[i+1] - 128) * 256) // 2 for i in range(0, len(raw), 2)]
        else:
            samples = [(b - 128) * 256 for b in raw]

    lines = []
    lines.append(f"#define {var_name.upper()}_LEN {len(samples)}")
    lines.append(f"#define {var_name.upper()}_RATE {framerate}")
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
    temp_wav_dir = os.path.join(assets_dir, "temp_sfx_wav")
    out_header = os.path.join(base_dir, "src", "systems", "embedded_audio.h")

    sfx_files = [
        ("SFX_BossDead.wav", "s_sfx_bossdead"),
        ("SFX_Congratulations.wav", "s_sfx_congratulations"),
        ("SFX_GameOver.wav", "s_sfx_gameover"),
        ("SFX_NadalLasso.wav", "s_sfx_nadallasso"),
        ("SFX_OHBH.wav", "s_sfx_ohbh"),
        ("SFX_Potro.wav", "s_sfx_potro"),
        ("SFX_Sampras.wav", "s_sfx_sampras"),
        ("SFX_Tweener.wav", "s_sfx_tweener"),
        ("SFX_YouWin.wav", "s_sfx_youwin"),
        ("SFX_ZombieAttack1.wav", "s_sfx_zombieattack1"),
        ("SFX_ZombieAttack2.wav", "s_sfx_zombieattack2"),
    ]

    print("Generating embedded audio header...")
    with open(out_header, "w") as out:
        out.write("#ifndef EMBEDDED_AUDIO_H\n#define EMBEDDED_AUDIO_H\n\n#include <stdint.h>\n\n")
        for fname, var_name in sfx_files:
            fpath = os.path.join(temp_wav_dir, fname)
            if not os.path.exists(fpath):
                fpath = os.path.join(assets_dir, fname)
            print(f"  Embedding {fname} -> {var_name}...")
            c_code = wav_to_c_array(fpath, var_name)
            out.write(c_code + "\n")
        out.write("#endif /* EMBEDDED_AUDIO_H */\n")

    print(f"Generated: {out_header} ({os.path.getsize(out_header)/1024:.1f} KB)")

if __name__ == "__main__":
    main()
