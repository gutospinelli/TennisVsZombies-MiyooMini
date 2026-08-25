#!/usr/bin/env python3
"""
Embeds converted TIM textures into C byte arrays for zero-latency in-memory rendering.
"""

import os
import sys

def tim_to_c_array(tim_path, var_name):
    if not os.path.exists(tim_path):
        return f"// {tim_path} not found\n"
    with open(tim_path, "rb") as f:
        data = f.read()
    
    # Parse TIM header (8-bit paletted: magic 0x10 0x00 0x00 0x00, mode 0x09 0x00 0x00 0x00)
    # CLUT header at offset 8: size (4B), x, y, w, h
    # Image data header follows CLUT
    clut_size = int.from_bytes(data[8:12], 'little')
    img_hdr_offset = 8 + clut_size
    img_size = int.from_bytes(data[img_hdr_offset:img_hdr_offset+4], 'little')

    clut_raw = data[8+12 : 8+clut_size] # 256 uint16 RGB555 colors
    img_raw = data[img_hdr_offset+12 : img_hdr_offset+img_size] # 8-bit indexed pixels

    lines = []
    lines.append(f"static const uint16_t {var_name}_clut[{len(clut_raw)//2}] = {{")
    for i in range(0, len(clut_raw), 2):
        col = int.from_bytes(clut_raw[i:i+2], 'little')
        lines.append(f"0x{col:04X},")
    lines.append("};\n")

    lines.append(f"static const uint8_t {var_name}_data[{len(img_raw)}] = {{")
    for i in range(0, len(img_raw), 16):
        chunk = img_raw[i:i+16]
        hex_str = ", ".join(f"0x{b:02X}" for b in chunk)
        lines.append(f"    {hex_str},")
    lines.append("};\n")

    return "\n".join(lines)

def main():
    base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    assets_dir = os.path.join(base_dir, "assets")
    out_header = os.path.join(base_dir, "src", "systems", "embedded_assets.h")

    print("Generating embedded assets header...")

    assets_to_embed = [
        ("player.tim", "s_tex_player"),
        ("zombies.tim", "s_tex_zombies"),
        ("boss_0.tim", "s_tex_boss0"),
        ("boss_1.tim", "s_tex_boss1"),
        ("boss_2.tim", "s_tex_boss2"),
        ("boss_3.tim", "s_tex_boss3"),
        ("boss_4.tim", "s_tex_boss4"),
        ("boss_5.tim", "s_tex_boss5"),
        ("boss_6.tim", "s_tex_boss6"),
        ("boss_7.tim", "s_tex_boss7"),
        ("court_0.tim", "s_tex_court0"),
        ("court_1.tim", "s_tex_court1"),
        ("court_2.tim", "s_tex_court2"),
        ("court_3.tim", "s_tex_court3"),
        ("court_4.tim", "s_tex_court4"),
        ("court_5.tim", "s_tex_court5"),
        ("court_6.tim", "s_tex_court6"),
        ("court_7.tim", "s_tex_court7"),
        ("ui.tim", "s_tex_ui"),
        ("splash.tim", "s_tex_splash"),
    ]

    with open(out_header, "w") as out:
        out.write("#ifndef EMBEDDED_ASSETS_H\n#define EMBEDDED_ASSETS_H\n\n#include <stdint.h>\n\n")
        for fname, var_name in assets_to_embed:
            fpath = os.path.join(assets_dir, fname)
            print(f"  Embedding {fname} -> {var_name}...")
            c_code = tim_to_c_array(fpath, var_name)
            out.write(c_code + "\n")
        out.write("#endif /* EMBEDDED_ASSETS_H */\n")

    print(f"Generated embedded assets: {out_header} ({os.path.getsize(out_header)/1024:.1f} KB)")

if __name__ == "__main__":
    main()
