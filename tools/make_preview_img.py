#!/usr/bin/env python3
"""
Generate OnionOS / Miyoo Mini Imgs preview boxart (256x192 PNG) for Tennis Vs Zombies
"""

import os
from PIL import Image, ImageDraw, ImageFont

def generate_preview():
    base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    src_assets = os.path.join(os.path.dirname(base_dir), "TennisVsZombies", "Assets.xcassets")
    out_dir = os.path.join(base_dir, "output", "Imgs")
    os.makedirs(out_dir, exist_ok=True)

    w, h = 256, 192
    preview = Image.new("RGBA", (w, h), (0, 0, 0, 255))

    # 1. Background Court (Floor - Clay/Saibro or Grass)
    floor_path = os.path.join(src_assets, "Floor.imageset", "Floor.png")
    if os.path.exists(floor_path):
        floor_img = Image.open(floor_path).convert("RGBA")
        # Crop top-left (Clay Court)
        fw, fh = floor_img.width // 2, floor_img.height // 2
        court_crop = floor_img.crop((0, 0, fw, fh)).resize((w, h), Image.Resampling.LANCZOS)
        preview.paste(court_crop, (0, 0))

    # 2. Tennis Net
    draw = ImageDraw.Draw(preview)
    net_y = 96
    # White net line
    draw.line([(15, net_y), (w - 15, net_y)], fill=(255, 255, 255, 240), width=2)
    # Net posts
    draw.rectangle([(13, net_y - 6), (15, net_y + 6)], fill=(120, 120, 120, 255))
    draw.rectangle([(w - 15, net_y - 6), (w - 13, net_y + 6)], fill=(120, 120, 120, 255))

    # 3. Boss (e.g. Guga Morten or Fed-Eater)
    boss_path = os.path.join(src_assets, "Boss_Guga.imageset", "Boss_Guga.png")
    if os.path.exists(boss_path):
        boss_img = Image.open(boss_path).convert("RGBA")
        # Extract first idle frame (512x512 with 32px padding)
        b_frame = boss_img.crop((32, 32, 544, 544)).resize((48, 48), Image.Resampling.LANCZOS)
        preview.paste(b_frame, (w // 2 - 24, 30), b_frame)

    # 4. Zombies
    zombies_path = os.path.join(src_assets, "Zombies.imageset", "Zumbis-2.png")
    if os.path.exists(zombies_path):
        z_img = Image.open(zombies_path).convert("RGBA")
        zw = z_img.width / 14
        zh = z_img.height / 6
        # Zombie 1 (Normal)
        z1 = z_img.crop((0, 0, int(zw), int(zh))).resize((28, 28), Image.Resampling.LANCZOS)
        preview.paste(z1, (45, 50), z1)
        # Zombie 2 (Skeleton)
        z2 = z_img.crop((0, int(zh * 2), int(zw), int(zh * 3))).resize((28, 28), Image.Resampling.LANCZOS)
        preview.paste(z2, (w - 75, 45), z2)
        # Zombie 3 (Strong)
        z3 = z_img.crop((0, int(zh), int(zw), int(zh * 2))).resize((28, 28), Image.Resampling.LANCZOS)
        preview.paste(z3, (w - 105, 65), z3)

    # 5. Player
    player_path = os.path.join(src_assets, "Player.imageset", "Player-2.png")
    if os.path.exists(player_path):
        p_img = Image.open(player_path).convert("RGBA")
        pw = p_img.width / 10
        ph = p_img.height / 6
        p_frame = p_img.crop((0, int(ph), int(pw), int(ph * 2))).resize((32, 32), Image.Resampling.LANCZOS) # Up facing
        preview.paste(p_frame, (w // 2 - 16, 125), p_frame)

    # 6. Tennis Ball Projectile
    ball_path = os.path.join(src_assets, "Projetile.imageset", "Ball-2.png")
    if os.path.exists(ball_path):
        ball_img = Image.open(ball_path).convert("RGBA").resize((10, 10), Image.Resampling.LANCZOS)
        preview.paste(ball_img, (w // 2 - 5, 105), ball_img)
        preview.paste(ball_img, (w // 2 + 15, 80), ball_img)

    # 7. Retro HUD Overlay
    # Top bar background
    top_overlay = Image.new("RGBA", (w, 20), (0, 0, 0, 160))
    preview.paste(top_overlay, (0, 0), top_overlay)

    # HP Bar
    draw.rectangle([(8, 6), (55, 13)], fill=(40, 40, 40, 255), outline=(120, 120, 120, 255))
    draw.rectangle([(9, 7), (48, 12)], fill=(0, 230, 0, 255)) # Green HP

    # XP Bar
    draw.rectangle([(68, 6), (110, 13)], fill=(40, 40, 40, 255), outline=(120, 120, 120, 255))
    draw.rectangle([(69, 7), (95, 12)], fill=(0, 220, 255, 255)) # Cyan XP

    # Special Bar (Yellow Glowing)
    draw.rectangle([(120, 6), (160, 13)], fill=(40, 40, 40, 255), outline=(120, 120, 120, 255))
    draw.rectangle([(121, 7), (155, 12)], fill=(255, 220, 0, 255))

    # Score Text
    try:
        font = ImageFont.load_default()
        draw.text((w - 70, 4), "042500", fill=(255, 255, 120, 255), font=font)
        draw.text((w // 2 - 32, 18), "GUGA MORTEN", fill=(255, 80, 80, 255), font=font)
    except:
        pass

    # Boss HP Bar
    draw.rectangle([(w // 2 - 50, 178), (w // 2 + 50, 185)], fill=(40, 0, 0, 255), outline=(180, 0, 0, 255))
    draw.rectangle([(w // 2 - 49, 179), (w // 2 + 25, 184)], fill=(255, 30, 30, 255))

    # Save to Imgs/
    out_path = os.path.join(out_dir, "TennisVsZombies.png")
    preview.save(out_path, "PNG")
    print(f"Generated preview image: {out_path} ({preview.size})")

    # Also save as TennisVsZombies.chd.png (some theme variants match full filename)
    out_path_ext = os.path.join(out_dir, "TennisVsZombies.chd.png")
    preview.save(out_path_ext, "PNG")
    print(f"Generated preview image (with ext): {out_path_ext}")

if __name__ == "__main__":
    generate_preview()
