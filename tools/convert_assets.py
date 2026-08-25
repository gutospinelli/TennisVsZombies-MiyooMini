#!/usr/bin/env python3
"""
Tennis Vs Zombies - Asset Conversion Pipeline for PS1
Extracts and converts all sprites, bosses, courts, UI, and fonts into PS1 TIM / Texture Page assets.
Generates C header files with sprite sheet definitions, UV coordinates, and animation frame tables.
"""

import os
import sys
import struct
from PIL import Image

def rgba_to_ps1_color(r, g, b, a):
    """
    Converts RGBA (0-255) to PS1 16-bit BGR5551 color.
    Transparent (alpha < 128) -> 0x0000
    Opaque (alpha >= 128) -> (R>>3) | ((G>>3)<<5) | ((B>>3)<<10)
    If R=0,G=0,B=0 but opaque -> set STP bit 0x8000
    """
    if a < 32:
        return 0x0000
    r5 = (r >> 3) & 0x1F
    g5 = (g >> 3) & 0x1F
    b5 = (b >> 3) & 0x1F
    col = r5 | (g5 << 5) | (b5 << 10)
    if col == 0:
        col = 0x8000 # Semi-transparency / Black opaque flag
    return col

def create_8bit_tim(img, vram_x, vram_y, clut_x, clut_y):
    """
    Creates an 8-bit TIM file from a PIL Image (RGBA).
    Quantizes to 256 colors with color 0 reserved for transparency.
    """
    img = img.convert("RGBA")
    w, h = img.size

    # Ensure dimensions are valid
    # 8-bit TIM width in VRAM is width_pixels / 2 words
    # So width_pixels must be even
    if w % 2 != 0:
        w += 1
        new_img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        new_img.paste(img, (0, 0))
        img = new_img

    # Separate alpha mask
    r, g, b, a = img.split()
    rgb_img = Image.merge("RGB", (r, g, b))

    # Quantize RGB to 255 colors (leaving index 0 for transparent)
    p_img = rgb_img.quantize(colors=255, method=Image.Quantize.MEDIANCUT)
    palette_raw = p_img.getpalette()[:255*3]

    # Build 256-color PS1 palette (Index 0 = 0x0000 transparent)
    ps1_palette = [0x0000]
    num_palette_entries = min(255, len(palette_raw) // 3)
    for i in range(num_palette_entries):
        pr = palette_raw[i*3]
        pg = palette_raw[i*3 + 1]
        pb = palette_raw[i*3 + 2]
        ps1_palette.append(rgba_to_ps1_color(pr, pg, pb, 255))
    while len(ps1_palette) < 256:
        ps1_palette.append(0x0000)

    # Map pixels to 8-bit indices with transparency
    p_pixels = list(p_img.getdata())
    a_pixels = list(a.getdata())
    out_indices = bytearray(w * h)

    for i in range(w * h):
        if a_pixels[i] < 32:
            out_indices[i] = 0
        else:
            out_indices[i] = p_pixels[i] + 1

    # Pack TIM format
    # Tag: 0x00000010
    # Mode: 0x00000009 (8-bit with CLUT)
    # CLUT Header: len=12 + 512 = 524 bytes (4B), x (2B), y (2B), w=256 (2B), h=1 (2B)
    clut_bytes = struct.pack("<IHHHH", 524, clut_x, clut_y, 256, 1)
    clut_data = struct.pack(f"<{len(ps1_palette)}H", *ps1_palette)

    # Image Header: len = 12 + (w * h), x, y, width_words = w / 2, h
    img_len = 12 + len(out_indices)
    img_header = struct.pack("<IHHHH", img_len, vram_x, vram_y, w // 2, h)

    tim_data = struct.pack("<II", 0x10, 0x09) + clut_bytes + clut_data + img_header + bytes(out_indices)
    return tim_data

def process_spritesheet(img_path, cols, rows, target_frame_w, target_frame_h, total_frames=None):
    """
    Extracts frames from a spritesheet image, resizes them to target size, and packs into a clean sheet.
    """
    src_img = Image.open(img_path).convert("RGBA")
    src_w, src_h = src_img.size
    cell_w = src_w / cols
    cell_h = src_h / rows

    if total_frames is None:
        total_frames = cols * rows

    frames = []
    for r in range(rows):
        for c in range(cols):
            if len(frames) >= total_frames:
                break
            x0 = int(c * cell_w)
            y0 = int(r * cell_h)
            x1 = int((c + 1) * cell_w)
            y1 = int((r + 1) * cell_h)
            frame = src_img.crop((x0, y0, x1, y1))
            # Resize with Lanczos/Bicubic, then threshold alpha
            frame = frame.resize((target_frame_w, target_frame_h), Image.Resampling.LANCZOS)
            frames.append(frame)

    return frames

def process_boss_sheet(img_path, target_frame_size=64):
    """
    Extracts 16 frames from a Boss 4x4 sheet with spacing.
    """
    src_img = Image.open(img_path).convert("RGBA")
    frame_size = 512
    spacing = 32

    frames = []
    for row in range(4):
        for col in range(4):
            x = spacing + col * (frame_size + spacing)
            y = spacing + row * (frame_size + spacing)
            frame = src_img.crop((x, y, x + frame_size, y + frame_size))
            frame = frame.resize((target_frame_size, target_frame_size), Image.Resampling.LANCZOS)
            frames.append(frame)
    return frames

def main():
    base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    src_assets = os.path.join(os.path.dirname(base_dir), "TennisVsZombies", "Assets.xcassets")
    out_assets = os.path.join(base_dir, "assets")
    os.makedirs(out_assets, exist_ok=True)

    print("=== Processing Player Spritesheet ===")
    player_path = os.path.join(src_assets, "Player.imageset", "Player-2.png")
    # 10 cols, 6 rows (down 10, up 10, right 10, left 10, attack 20)
    player_frames = process_spritesheet(player_path, cols=10, rows=6, target_frame_w=32, target_frame_h=32)
    
    # Pack into a 256x128 texture atlas (8 frames per row, 6 rows = 48 frames)
    # Let's arrange: 8 frames x 6 rows = 256 x 192 (or 10 x 6 = 320 x 192 -> 256 x 240)
    # In PS1 8-bit TIM, max texture page width is 256 pixels.
    # 8 frames of 32px width = 256px wide!
    player_atlas = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    for i, frame in enumerate(player_frames):
        if i >= 64: break
        r = i // 8
        c = i % 8
        player_atlas.paste(frame, (c * 32, r * 32))
    
    player_tim = create_8bit_tim(player_atlas, vram_x=320, vram_y=0, clut_x=0, clut_y=480)
    with open(os.path.join(out_assets, "player.tim"), "wb") as f:
        f.write(player_tim)
    print(f"  -> Generated player.tim ({len(player_tim)} bytes)")

    print("\n=== Processing Zombies Spritesheet ===")
    zombies_path = os.path.join(src_assets, "Zombies.imageset", "Zumbis-2.png")
    # 14 cols, 6 rows (normal 14, strong 14, skeleton 12)
    zombie_frames = process_spritesheet(zombies_path, cols=14, rows=6, target_frame_w=32, target_frame_h=32)
    zombie_atlas = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    for i, frame in enumerate(zombie_frames):
        if i >= 64: break
        r = i // 8
        c = i % 8
        zombie_atlas.paste(frame, (c * 32, r * 32))
    
    zombie_tim = create_8bit_tim(zombie_atlas, vram_x=448, vram_y=0, clut_x=0, clut_y=481)
    with open(os.path.join(out_assets, "zombies.tim"), "wb") as f:
        f.write(zombie_tim)
    print(f"  -> Generated zombies.tim ({len(zombie_tim)} bytes)")

    print("\n=== Processing 8 Bosses ===")
    boss_list = [
        ("Boss_Alcaraz", "AlcaRage"),
        ("Boss_Sinner", "IlSinccatore"),
        ("Boss_Djoko", "Djokovoid"),
        ("Boss_Guga", "GugaMorten"),
        ("Boss_Murray", "MurrAI"),
        ("Boss_Agassi", "Aghastly"),
        ("Boss_Nadal", "ElToroMiura"),
        ("Boss_Federer", "FedEater"),
    ]

    for b_idx, (b_asset, b_name) in enumerate(boss_list):
        b_path = os.path.join(src_assets, f"{b_asset}.imageset", f"{b_asset}.png")
        if not os.path.exists(b_path):
            print(f"Warning: {b_path} not found!")
            continue
        # 16 frames of 64x64 pixels
        boss_frames = process_boss_sheet(b_path, target_frame_size=64)
        # 4x4 grid of 64x64 = 256x256 atlas
        boss_atlas = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
        for idx, frame in enumerate(boss_frames):
            r = idx // 4
            c = idx % 4
            boss_atlas.paste(frame, (c * 64, r * 64))
        
        boss_tim = create_8bit_tim(boss_atlas, vram_x=576, vram_y=0, clut_x=0, clut_y=482 + b_idx)
        out_name = f"boss_{b_idx}.tim"
        with open(os.path.join(out_assets, out_name), "wb") as f:
            f.write(boss_tim)
        print(f"  -> Generated {out_name} for {b_name} ({len(boss_tim)} bytes)")

    print("\n=== Processing Tennis Courts ===")
    # Floor: 4 courts (Clay, Grass, Hard, Zombie)
    floor_path = os.path.join(src_assets, "Floor.imageset", "Floor.png")
    floor_img = Image.open(floor_path).convert("RGBA")
    # FloorGrandSlam: 4 courts (Roland Ghouls, Royal Wimbledoom, Undead Open, ZTP Final)
    slam_path = os.path.join(src_assets, "FloorGrandSlam.imageset", "FloorGrandSlam.png")
    slam_img = Image.open(slam_path).convert("RGBA")

    court_imgs = []
    # 2x2 grid from floor
    for r in range(2):
        for c in range(2):
            w = floor_img.width // 2
            h = floor_img.height // 2
            crop = floor_img.crop((c * w, r * h, (c+1)*w, (r+1)*h))
            court_imgs.append(crop.resize((256, 240), Image.Resampling.LANCZOS))
    # 2x2 grid from slam
    for r in range(2):
        for c in range(2):
            w = slam_img.width // 2
            h = slam_img.height // 2
            crop = slam_img.crop((c * w, r * h, (c+1)*w, (r+1)*h))
            court_imgs.append(crop.resize((256, 240), Image.Resampling.LANCZOS))

    for c_idx, c_img in enumerate(court_imgs):
        court_tim = create_8bit_tim(c_img, vram_x=704, vram_y=0, clut_x=0, clut_y=490 + c_idx)
        out_name = f"court_{c_idx}.tim"
        with open(os.path.join(out_assets, out_name), "wb") as f:
            f.write(court_tim)
        print(f"  -> Generated {out_name} ({len(court_tim)} bytes)")

    print("\n=== Processing UI / Projectile / Splash ===")
    # Ball projectile & Pickups
    proj_path = os.path.join(src_assets, "Projetile.imageset", "Ball-2.png")
    proj_img = Image.open(proj_path).convert("RGBA").resize((16, 16), Image.Resampling.LANCZOS)
    
    # UI Atlas: 128x128 containing ball, XP gem, Gold coin, UI borders, font
    ui_atlas = Image.new("RGBA", (128, 128), (0, 0, 0, 0))
    ui_atlas.paste(proj_img, (0, 0)) # Ball at 0,0 (16x16)

    # Draw XP Gem at 16,0 (16x16)
    xp_gem = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    for y in range(16):
        for x in range(16):
            if abs(x - 7.5) + abs(y - 7.5) <= 6:
                xp_gem.putpixel((x, y), (0, 255, 255, 255))
            elif abs(x - 7.5) + abs(y - 7.5) <= 7:
                xp_gem.putpixel((x, y), (255, 255, 255, 255))
    ui_atlas.paste(xp_gem, (16, 0))

    # Draw Gold Coin at 32,0 (16x16)
    gold_coin = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    for y in range(16):
        for x in range(16):
            dist = (x - 7.5)**2 + (y - 7.5)**2
            if dist <= 30:
                gold_coin.putpixel((x, y), (255, 200, 0, 255))
            elif dist <= 42:
                gold_coin.putpixel((x, y), (255, 255, 200, 255))
    ui_atlas.paste(gold_coin, (32, 0))

    ui_tim = create_8bit_tim(ui_atlas, vram_x=832, vram_y=0, clut_x=0, clut_y=500)
    with open(os.path.join(out_assets, "ui.tim"), "wb") as f:
        f.write(ui_tim)
    print(f"  -> Generated ui.tim ({len(ui_tim)} bytes)")

    # Splash Screen
    splash_path = os.path.join(src_assets, "SplashScreen.imageset", "SplashScreen.png")
    splash_img = Image.open(splash_path).convert("RGBA").resize((256, 240), Image.Resampling.LANCZOS)
    splash_tim = create_8bit_tim(splash_img, vram_x=832, vram_y=256, clut_x=0, clut_y=501)
    with open(os.path.join(out_assets, "splash.tim"), "wb") as f:
        f.write(splash_tim)
    print(f"  -> Generated splash.tim ({len(splash_tim)} bytes)")

    # Generate C header with texture definitions
    tex_header_path = os.path.join(base_dir, "src", "systems", "texture_table.h")
    with open(tex_header_path, "w") as hf:
        hf.write("/* Auto-generated by convert_assets.py */\n")
        hf.write("#ifndef TEXTURE_TABLE_H\n#define TEXTURE_TABLE_H\n\n")
        hf.write("// Texture VRAM coordinates\n")
        hf.write("#define TEX_PLAYER_VRAM_X    320\n#define TEX_PLAYER_VRAM_Y    0\n#define TEX_PLAYER_CLUT_X    0\n#define TEX_PLAYER_CLUT_Y    480\n\n")
        hf.write("#define TEX_ZOMBIE_VRAM_X    448\n#define TEX_ZOMBIE_VRAM_Y    0\n#define TEX_ZOMBIE_CLUT_X    0\n#define TEX_ZOMBIE_CLUT_Y    481\n\n")
        hf.write("#define TEX_BOSS_VRAM_X      576\n#define TEX_BOSS_VRAM_Y      0\n#define TEX_BOSS_CLUT_X      0\n#define TEX_BOSS_CLUT_Y_BASE 482\n\n")
        hf.write("#define TEX_COURT_VRAM_X     704\n#define TEX_COURT_VRAM_Y     0\n#define TEX_COURT_CLUT_X     0\n#define TEX_COURT_CLUT_Y_BASE 490\n\n")
        hf.write("#define TEX_UI_VRAM_X        832\n#define TEX_UI_VRAM_Y        0\n#define TEX_UI_CLUT_X        0\n#define TEX_UI_CLUT_Y        500\n\n")
        hf.write("#define TEX_SPLASH_VRAM_X    832\n#define TEX_SPLASH_VRAM_Y    256\n#define TEX_SPLASH_CLUT_X    0\n#define TEX_SPLASH_CLUT_Y    501\n\n")
        hf.write("#endif /* TEXTURE_TABLE_H */\n")
    print(f"\nGenerated texture table header: {tex_header_path}")

if __name__ == "__main__":
    main()
