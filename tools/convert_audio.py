#!/usr/bin/env python3
"""
Tennis Vs Zombies - Audio Conversion Pipeline for PS1
Converts MP3 soundtracks to 44.1kHz 16-bit Stereo CD-DA tracks
Converts SFX to PS1 SPU VAG ADPCM format
"""

import os
import sys
import math
import struct
import wave
import subprocess

# SPU ADPCM Table
K0 = [0.0, 60.0/64.0, 115.0/64.0, 98.0/64.0, 122.0/64.0]
K1 = [0.0, 0.0, -52.0/64.0, -55.0/64.0, -60.0/64.0]

def encode_vag_block(samples, s_1, s_2, flags=0):
    """
    Encodes 28 PCM samples into 16-byte PS1 SPU VAG block.
    """
    best_filter = 0
    best_shift = 0
    best_error = float('inf')
    best_nibbles = [0] * 28
    best_s1 = s_1
    best_s2 = s_2

    for f in range(5):
        k0 = K0[f]
        k1 = K1[f]

        # Find maximum prediction difference
        max_diff = 0
        cur_s1 = s_1
        cur_s2 = s_2
        for i in range(28):
            predicted = int(cur_s1 * k0 + cur_s2 * k1)
            diff = abs(samples[i] - predicted)
            if diff > max_diff:
                max_diff = diff
            cur_s2 = cur_s1
            cur_s1 = samples[i]

        # Calculate shift
        shift = 0
        while (max_diff > 7) and (shift < 12):
            max_diff = (max_diff + 1) >> 1
            shift += 1

        # Test encoding and calculate error
        cur_s1 = s_1
        cur_s2 = s_2
        total_error = 0
        nibbles = [0] * 28

        for i in range(28):
            predicted = int(cur_s1 * k0 + cur_s2 * k1)
            diff = samples[i] - predicted
            # Quantize
            scale = 1 << shift
            nibble = int(math.floor(float(diff) / scale + 0.5))
            if nibble > 7:
                nibble = 7
            elif nibble < -8:
                nibble = -8

            nibbles[i] = nibble & 0x0F
            # Reconstruct
            nib_val = nibble
            recon = predicted + (nib_val << shift)
            if recon > 32767:
                recon = 32767
            elif recon < -32768:
                recon = -32768

            total_error += abs(samples[i] - recon)
            cur_s2 = cur_s1
            cur_s1 = recon

        if total_error < best_error:
            best_error = total_error
            best_filter = f
            best_shift = shift
            best_nibbles = nibbles
            best_s1 = cur_s1
            best_s2 = cur_s2

    # Pack into 16 bytes
    header_byte = (best_shift & 0x0F) | ((best_filter & 0x0F) << 4)
    flag_byte = flags & 0xFF
    block = bytearray(16)
    block[0] = header_byte
    block[1] = flag_byte

    for i in range(14):
        low = best_nibbles[2 * i] & 0x0F
        high = (best_nibbles[2 * i + 1] & 0x0F) << 4
        block[2 + i] = low | high

    return bytes(block), best_s1, best_s2

def convert_wav_to_vag(wav_path, vag_path, sample_name="SFX"):
    """
    Converts 16-bit mono WAV to PS1 VAG file.
    """
    with wave.open(wav_path, 'rb') as wf:
        nchannels = wf.getnchannels()
        sampwidth = wf.getsampwidth()
        framerate = wf.getframerate()
        nframes = wf.getnframes()
        raw_data = wf.readframes(nframes)

    # Convert to 16-bit mono samples
    if sampwidth == 2:
        fmt = f"<{nframes * nchannels}h"
        all_samples = struct.unpack(fmt, raw_data)
        if nchannels == 2:
            # Downmix stereo to mono
            samples = [(all_samples[i*2] + all_samples[i*2+1]) // 2 for i in range(nframes)]
        else:
            samples = list(all_samples)
    elif sampwidth == 1:
        fmt = f"<{nframes * nchannels}B"
        all_samples = struct.unpack(fmt, raw_data)
        samples = [(int(s) - 128) * 256 for s in all_samples]
    else:
        raise ValueError(f"Unsupported sample width: {sampwidth}")

    # Pad samples to multiple of 28
    pad_len = (28 - (len(samples) % 28)) % 28
    samples.extend([0] * pad_len)

    blocks = []
    s_1 = 0
    s_2 = 0
    num_blocks = len(samples) // 28

    for b in range(num_blocks):
        block_samples = samples[b*28 : (b+1)*28]
        is_last = (b == num_blocks - 1)
        flags = 0x07 if is_last else 0x00
        block_bytes, s_1, s_2 = encode_vag_block(block_samples, s_1, s_2, flags=flags)
        blocks.append(block_bytes)

    # Trailing empty block with end flag
    trailing_block, _, _ = encode_vag_block([0]*28, 0, 0, flags=0x07)
    blocks.append(trailing_block)

    data_size = len(blocks) * 16

    # VAG Header (48 bytes)
    name_bytes = sample_name[:15].encode('ascii')
    name_field = name_bytes + b'\x00' * (16 - len(name_bytes))

    header = struct.pack(
        ">4sIIII12s16s",
        b"VAGp",
        0x00000020,
        0,
        data_size,
        framerate,
        b"\x00" * 12,
        name_field
    )

    with open(vag_path, 'wb') as out_f:
        out_f.write(header)
        for blk in blocks:
            out_f.write(blk)

    print(f"  -> Converted {wav_path} to {vag_path} ({framerate}Hz, {data_size} bytes data, {len(blocks)} blocks)")

def main():
    base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    src_dir = os.path.join(os.path.dirname(base_dir), "TennisVsZombies")
    assets_dir = os.path.join(base_dir, "assets")
    os.makedirs(assets_dir, exist_ok=True)

    print("=== Converting CD-DA Music Tracks ===")
    tracks = [
        ("MenuSoundTrack.mp3", "Track02_Menu.wav"),
        ("RegularSoundTrack.mp3", "Track03_Regular.wav"),
        ("BossSoundtrack.mp3", "Track04_Boss.wav"),
        ("LastBossSoundtrack.mp3", "Track05_LastBoss.wav"),
    ]

    for mp3_name, wav_name in tracks:
        mp3_path = os.path.join(src_dir, mp3_name)
        wav_path = os.path.join(assets_dir, wav_name)
        if not os.path.exists(mp3_path):
            print(f"Error: {mp3_path} not found!")
            continue
        print(f"Converting {mp3_name} -> {wav_name} (44.1kHz Stereo 16-bit CD-DA)...")
        cmd = ["/usr/bin/afconvert", "-f", "WAVE", "-d", "LEI16@44100", "-c", "2", mp3_path, wav_path]
        subprocess.run(cmd, check=True)

    print("\n=== Converting SFX to PS1 SPU VAG ADPCM ===")
    sfx_files = [
        "SFX_BossDead.mp3",
        "SFX_Congratulations.mp3",
        "SFX_GameOver.mp3",
        "SFX_NadalLasso.mp3",
        "SFX_OHBH.mp3",
        "SFX_Potro.mp3",
        "SFX_Sampras.mp3",
        "SFX_Tweener.mp3",
        "SFX_YouWin.mp3",
        "SFX_ZombieAttack1.mp3",
        "SFX_ZombieAttack2.mp3",
    ]

    temp_wav_dir = os.path.join(assets_dir, "temp_sfx_wav")
    os.makedirs(temp_wav_dir, exist_ok=True)

    vag_info = []

    for sfx in sfx_files:
        mp3_path = os.path.join(src_dir, sfx)
        base_name = os.path.splitext(sfx)[0]
        temp_wav = os.path.join(temp_wav_dir, f"{base_name}.wav")
        vag_path = os.path.join(assets_dir, f"{base_name}.vag")

        # Convert to 22050Hz 16-bit mono for crisp PS1 SFX
        cmd = ["/usr/bin/afconvert", "-f", "WAVE", "-d", "LEI16@22050", "-c", "1", mp3_path, temp_wav]
        subprocess.run(cmd, check=True)

        convert_wav_to_vag(temp_wav, vag_path, sample_name=base_name)
        vag_size = os.path.getsize(vag_path)
        vag_info.append((base_name, vag_size))

    # Generate C header with SPU SFX IDs and sizes
    sfx_header_path = os.path.join(base_dir, "src", "systems", "sfx_table.h")
    os.makedirs(os.path.dirname(sfx_header_path), exist_ok=True)
    with open(sfx_header_path, "w") as hf:
        hf.write("/* Auto-generated by convert_audio.py */\n")
        hf.write("#ifndef SFX_TABLE_H\n#define SFX_TABLE_H\n\n")
        hf.write("typedef enum {\n")
        for i, (name, _) in enumerate(vag_info):
            hf.write(f"    SFX_ID_{name.upper()} = {i},\n")
        hf.write(f"    SFX_COUNT = {len(vag_info)}\n")
        hf.write("} SFX_ID;\n\n")
        
        hf.write("typedef struct {\n    const char *name;\n    const char *filename;\n    int size;\n} SFX_Entry;\n\n")
        hf.write("static const SFX_Entry g_sfx_entries[SFX_COUNT] = {\n")
        for name, size in vag_info:
            hf.write(f'    {{ "{name}", "{name}.VAG", {size} }},\n')
        hf.write("};\n\n")
        hf.write("#endif /* SFX_TABLE_H */\n")
    print(f"\nGenerated SFX table header: {sfx_header_path}")

if __name__ == "__main__":
    main()
