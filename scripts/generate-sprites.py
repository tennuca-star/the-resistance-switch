#!/usr/bin/env python3
"""Deterministic generator for 256x256 OLED Tactical Espionage PNG sprites & Switch icon.jpg."""
import math
import os
import shutil
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS_DIR = os.path.join(ROOT, "assets", "sprites")
ROMFS_DIR = os.path.join(ROOT, "romfs", "sprites")
os.makedirs(ASSETS_DIR, exist_ok=True)
os.makedirs(ROMFS_DIR, exist_ok=True)

SIZE = 512  # 2x supersampling -> downsampled to 256x256 LANCZOS


def hex_rgba(hex_str, alpha=255):
    h = hex_str.lstrip("#")
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), alpha)


def new_canvas():
    return Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))


def add_glow(img, color_hex, radius=18, strength=130):
    alpha = img.split()[3]
    glow = Image.new("RGBA", img.size, hex_rgba(color_hex, strength))
    glow.putalpha(alpha.point(lambda a: int(a * (strength / 255.0))))
    glow = glow.filter(ImageFilter.GaussianBlur(radius))
    return Image.alpha_composite(glow, img)


def shield_points(cx, cy, w, h):
    return [
        (cx, cy - h * 0.50),
        (cx + w * 0.48, cy - h * 0.34),
        (cx + w * 0.44, cy + h * 0.12),
        (cx, cy + h * 0.50),
        (cx - w * 0.44, cy + h * 0.12),
        (cx - w * 0.48, cy - h * 0.34),
    ]


def star_points(cx, cy, outer_r, inner_r, points=5):
    pts = []
    for i in range(points * 2):
        angle = -math.pi / 2 + i * math.pi / points
        r = outer_r if i % 2 == 0 else inner_r
        pts.append((cx + math.cos(angle) * r, cy + math.sin(angle) * r))
    return pts


def draw_resistance_shield():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    pts = shield_points(256, 256, 360, 410)
    d.polygon(pts, fill=hex_rgba("#0B3B5E"), outline=hex_rgba("#0EA5E9"), width=18)
    inner = shield_points(256, 256, 270, 310)
    d.polygon(inner, fill=hex_rgba("#0EA5E9", 60), outline=hex_rgba("#38BDF8"), width=8)
    # Crisp check / chevron emblem inside
    d.line([(182, 260), (236, 314), (336, 198)], fill=hex_rgba("#F9FAFB"), width=28, joint="curve")
    return add_glow(img, "#0EA5E9")


def draw_spy_mask():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    # Hex tactical badge + sharp visor mask
    d.ellipse([56, 56, 456, 456], fill=hex_rgba("#3B0D14"), outline=hex_rgba("#EF4444"), width=18)
    mask = [(110, 210), (256, 175), (402, 210), (382, 312), (296, 326), (256, 286), (216, 326), (130, 312)]
    d.polygon(mask, fill=hex_rgba("#111827"), outline=hex_rgba("#EF4444"), width=12)
    # Glowing red eyes
    d.polygon([(156, 244), (226, 232), (216, 274), (166, 274)], fill=hex_rgba("#EF4444"))
    d.polygon([(356, 244), (286, 232), (296, 274), (346, 274)], fill=hex_rgba("#EF4444"))
    return add_glow(img, "#EF4444")


def draw_commander_star():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    d.ellipse([56, 56, 456, 456], fill=hex_rgba("#0C2F4D"), outline=hex_rgba("#38BDF8"), width=18)
    d.ellipse([96, 96, 416, 416], outline=hex_rgba("#FACC15"), width=8)
    d.polygon(star_points(256, 256, 145, 62), fill=hex_rgba("#38BDF8"), outline=hex_rgba("#F9FAFB"), width=10)
    return add_glow(img, "#38BDF8")


def draw_bodyguard_shield():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    pts = shield_points(256, 256, 360, 410)
    d.polygon(pts, fill=hex_rgba("#0A3B3A"), outline=hex_rgba("#14B8A6"), width=18)
    # Crossed tactical guard bar / plus emblem
    d.rounded_rectangle([226, 150, 286, 355], radius=14, fill=hex_rgba("#F9FAFB"))
    d.rounded_rectangle([156, 220, 356, 280], radius=14, fill=hex_rgba("#F9FAFB"))
    d.ellipse([232, 226, 280, 274], fill=hex_rgba("#14B8A6"))
    return add_glow(img, "#14B8A6")


def draw_false_commander():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    d.ellipse([56, 56, 456, 456], fill=hex_rgba("#2E104E"), outline=hex_rgba("#A855F7"), width=18)
    d.polygon(star_points(256, 256, 145, 62), fill=hex_rgba("#A855F7"), outline=hex_rgba("#F43F5E"), width=12)
    # Diagonal glitch slash showing disguise
    d.line([(125, 385), (385, 125)], fill=hex_rgba("#EF4444"), width=22)
    return add_glow(img, "#A855F7")


def draw_assassin_crosshair():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    d.ellipse([64, 64, 448, 448], fill=hex_rgba("#380B18"), outline=hex_rgba("#F43F5E"), width=18)
    d.ellipse([136, 136, 376, 376], outline=hex_rgba("#F9FAFB"), width=12)
    d.line([(256, 44), (256, 180)], fill=hex_rgba("#F43F5E"), width=20)
    d.line([(256, 332), (256, 468)], fill=hex_rgba("#F43F5E"), width=20)
    d.line([(44, 256), (180, 256)], fill=hex_rgba("#F43F5E"), width=20)
    d.line([(332, 256), (468, 256)], fill=hex_rgba("#F43F5E"), width=20)
    d.ellipse([232, 232, 280, 280], fill=hex_rgba("#FACC15"))
    return add_glow(img, "#F43F5E")


def draw_deep_cover():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    d.ellipse([64, 64, 448, 448], fill=hex_rgba("#3B1C08"), outline=hex_rgba("#F97316"), width=18)
    # Stealth radar wave + hidden hood silhouette
    d.arc([120, 120, 392, 392], start=200, end=340, fill=hex_rgba("#F97316"), width=16)
    d.polygon([(256, 145), (350, 345), (162, 345)], fill=hex_rgba("#111827"), outline=hex_rgba("#F97316"), width=14)
    d.ellipse([212, 235, 300, 285], fill=hex_rgba("#F97316"))
    d.line([(160, 355), (352, 165)], fill=hex_rgba("#F9FAFB"), width=18)
    return add_glow(img, "#F97316")


def draw_blind_spy():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    d.ellipse([64, 64, 448, 448], fill=hex_rgba("#3D0C26"), outline=hex_rgba("#EC4899"), width=18)
    # Eye contour with bold blindfold band
    d.ellipse([116, 186, 396, 326], fill=hex_rgba("#111827"), outline=hex_rgba("#EC4899"), width=14)
    d.ellipse([216, 216, 296, 296], fill=hex_rgba("#EC4899"))
    d.rounded_rectangle([96, 224, 416, 288], radius=16, fill=hex_rgba("#F9FAFB"), outline=hex_rgba("#EC4899"), width=10)
    return add_glow(img, "#EC4899")


def draw_leader_crown():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    pts = [(90, 370), (74, 170), (176, 250), (256, 124), (336, 250), (438, 170), (422, 370)]
    d.polygon(pts, fill=hex_rgba("#FACC15"), outline=hex_rgba("#FEF08A"), width=14)
    d.rounded_rectangle([90, 368, 422, 412], radius=14, fill=hex_rgba("#CA8A04"), outline=hex_rgba("#FEF08A"), width=8)
    for cx, cy in [(74, 162), (256, 116), (438, 162)]:
        d.ellipse([cx - 22, cy - 22, cx + 22, cy + 22], fill=hex_rgba("#F9FAFB"), outline=hex_rgba("#FACC15"), width=8)
    return add_glow(img, "#FACC15")


def draw_card_success():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([84, 52, 428, 460], radius=34, fill=hex_rgba("#0A2E4D"), outline=hex_rgba("#0EA5E9"), width=18)
    d.ellipse([156, 156, 356, 356], fill=hex_rgba("#0EA5E9", 70), outline=hex_rgba("#38BDF8"), width=12)
    d.line([(192, 258), (242, 308), (328, 206)], fill=hex_rgba("#F9FAFB"), width=26, joint="curve")
    return add_glow(img, "#0EA5E9")


def draw_card_sabotage():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([84, 52, 428, 460], radius=34, fill=hex_rgba("#3D0B12"), outline=hex_rgba("#EF4444"), width=18)
    d.ellipse([156, 156, 356, 356], fill=hex_rgba("#EF4444", 70), outline=hex_rgba("#F43F5E"), width=12)
    d.line([(196, 196), (316, 316)], fill=hex_rgba("#F9FAFB"), width=26)
    d.line([(316, 196), (196, 316)], fill=hex_rgba("#F9FAFB"), width=26)
    return add_glow(img, "#EF4444")


def draw_skull_alert():
    img = new_canvas()
    d = ImageDraw.Draw(img)
    tri = [(256, 62), (452, 420), (60, 420)]
    d.polygon(tri, fill=hex_rgba("#450A0A"), outline=hex_rgba("#EF4444"), width=20)
    d.rounded_rectangle([234, 174, 278, 306], radius=16, fill=hex_rgba("#FACC15"))
    d.ellipse([232, 334, 280, 382], fill=hex_rgba("#FACC15"))
    return add_glow(img, "#EF4444")


def draw_switch_icon():
    img = Image.new("RGB", (512, 512), (5, 7, 12))
    d = ImageDraw.Draw(img)
    # Split blue/red tactical background
    d.polygon([(0, 0), (512, 0), (0, 512)], fill=(9, 34, 58))
    d.polygon([(512, 0), (512, 512), (0, 512)], fill=(58, 12, 20))
    d.line([(512, 0), (0, 512)], fill=(250, 204, 21), width=14)
    # Shield + Mask center emblem
    pts = shield_points(256, 240, 260, 290)
    d.polygon(pts, fill=(17, 24, 39), outline=(250, 204, 21), width=16)
    d.polygon(star_points(256, 232, 74, 32), fill=(14, 165, 233), outline=(249, 250, 251), width=6)
    # Bottom accent bar
    d.rounded_rectangle([64, 412, 448, 468], radius=16, fill=(17, 24, 39), outline=(14, 165, 233), width=6)
    d.rounded_rectangle([78, 426, 250, 454], radius=10, fill=(14, 165, 233))
    d.rounded_rectangle([262, 426, 434, 454], radius=10, fill=(239, 68, 68))
    return img.resize((256, 256), Image.Resampling.LANCZOS)


SPRITES = {
    "resistance_shield": draw_resistance_shield,
    "spy_mask": draw_spy_mask,
    "commander_star": draw_commander_star,
    "bodyguard_shield": draw_bodyguard_shield,
    "false_commander": draw_false_commander,
    "assassin_crosshair": draw_assassin_crosshair,
    "deep_cover": draw_deep_cover,
    "blind_spy": draw_blind_spy,
    "leader_crown": draw_leader_crown,
    "card_success": draw_card_success,
    "card_sabotage": draw_card_sabotage,
    "skull_alert": draw_skull_alert,
}


def main():
    for name, fn in SPRITES.items():
        rendered = fn().resize((256, 256), Image.Resampling.LANCZOS)
        asset_path = os.path.join(ASSETS_DIR, f"{name}.png")
        romfs_path = os.path.join(ROMFS_DIR, f"{name}.png")
        rendered.save(asset_path, "PNG")
        shutil.copy2(asset_path, romfs_path)
    icon_img = draw_switch_icon()
    icon_img.save(os.path.join(ROOT, "icon.jpg"), "JPEG", quality=92)
    print(f"Generated {len(SPRITES)} sprites (256x256 PNG) + icon.jpg (256x256 JPEG).")


if __name__ == "__main__":
    main()
