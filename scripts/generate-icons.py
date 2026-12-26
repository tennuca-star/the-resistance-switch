#!/usr/bin/env python3
"""Gera 12 ícones HD (256x256 RGBA) com contraste OLED e brilho metálico
para leitura nítida a 3 metros da TV no Nintendo Switch."""
import math, os
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(__file__), "..", "native", "romfs", "sprites")
os.makedirs(OUT, exist_ok=True)
S = 256
C = S // 2


def base_badge(bg_inner, ring_col, glow_col):
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse([20, 20, S - 20, S - 20], outline=glow_col + (180,), width=14)
    glow = glow.filter(ImageFilter.GaussianBlur(10))
    img = Image.alpha_composite(img, glow)
    d = ImageDraw.Draw(img)
    d.ellipse([24, 24, S - 24, S - 24], fill=bg_inner + (255,), outline=ring_col + (255,), width=9)
    d.ellipse([36, 36, S - 36, S - 36], outline=(255, 255, 255, 45), width=3)
    return img, d


def draw_star(d, cx, cy, r_out, r_in, pts, fill, outline=None, width=4):
    poly = []
    for i in range(pts * 2):
        r = r_out if i % 2 == 0 else r_in
        a = -math.pi / 2 + i * math.pi / pts
        poly.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    d.polygon(poly, fill=fill, outline=outline)
    if outline and width > 1:
        d.line(poly + [poly[0]], fill=outline, width=width, joint="curve")


def draw_shield(d, cx, cy, w, h, fill, outline):
    pts = [
        (cx, cy - h // 2),
        (cx + w // 2, cy - h // 3),
        (cx + w // 2 - 8, cy + h // 8),
        (cx, cy + h // 2),
        (cx - w // 2 + 8, cy + h // 8),
        (cx - w // 2, cy - h // 3),
    ]
    d.polygon(pts, fill=fill)
    d.line(pts + [pts[0]], fill=outline, width=8, joint="curve")


def save(name, img):
    path = os.path.join(OUT, f"{name}.png")
    img.save(path, "PNG", optimize=True)


# 1. resistance_shield
img, d = base_badge((9, 34, 58), (14, 165, 233), (56, 189, 248))
draw_shield(d, C, C + 4, 126, 146, (14, 165, 233, 255), (224, 242, 254, 255))
draw_shield(d, C, C + 6, 86, 102, (7, 89, 133, 255), (125, 211, 252, 255))
draw_star(d, C, C + 4, 30, 13, 5, (248, 250, 252, 255))
save("resistance_shield", img)

# 2. spy_mask
img, d = base_badge((52, 10, 18), (239, 68, 68), (248, 113, 113))
hood = [(C, 48), (192, 102), (180, 194), (C, 212), (76, 194), (64, 102)]
d.polygon(hood, fill=(127, 29, 29, 255), outline=(252, 165, 165, 255))
d.line(hood + [hood[0]], fill=(252, 165, 165, 255), width=7)
d.polygon([(82, 118), (118, 128), (110, 144), (80, 136)], fill=(254, 242, 242, 255))
d.polygon([(174, 118), (138, 128), (146, 144), (176, 136)], fill=(254, 242, 242, 255))
d.line([(104, 174), (152, 174)], fill=(239, 68, 68, 255), width=7)
save("spy_mask", img)

# 3. leader_crown
img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)
pts = [(36, 188), (28, 84), (84, 132), (C, 54), (172, 132), (228, 84), (220, 188)]
d.polygon(pts, fill=(250, 204, 21, 255))
d.line(pts + [pts[0]], fill=(254, 249, 195, 255), width=9, joint="curve")
d.rounded_rectangle([36, 184, 220, 214], radius=10, fill=(202, 138, 4, 255), outline=(254, 240, 138, 255), width=6)
for gx in (76, C, 180):
    d.ellipse([gx - 11, 188, gx + 11, 210], fill=(14, 165, 233, 255), outline=(255, 255, 255, 255), width=3)
save("leader_crown", img)

# 4. card_success
img, d = base_badge((8, 42, 68), (56, 189, 248), (14, 165, 233))
d.line([(72, 132), (112, 174), (188, 86)], fill=(248, 250, 252, 255), width=22, joint="curve")
d.line([(72, 132), (112, 174), (188, 86)], fill=(56, 189, 248, 255), width=12, joint="curve")
save("card_success", img)

# 5. card_sabotage
img, d = base_badge((64, 10, 18), (239, 68, 68), (239, 68, 68))
d.line([(76, 76), (180, 180)], fill=(254, 226, 226, 255), width=24)
d.line([(180, 76), (76, 180)], fill=(254, 226, 226, 255), width=24)
d.line([(76, 76), (180, 180)], fill=(239, 68, 68, 255), width=12)
d.line([(180, 76), (76, 180)], fill=(239, 68, 68, 255), width=12)
save("card_sabotage", img)

# 6. commander_star
img, d = base_badge((8, 38, 64), (56, 189, 248), (250, 204, 21))
draw_star(d, C, C, 78, 34, 5, (250, 204, 21, 255), (254, 249, 195, 255), 6)
save("commander_star", img)

# 7. bodyguard_shield
img, d = base_badge((10, 44, 48), (45, 212, 191), (45, 212, 191))
draw_shield(d, C, C + 4, 128, 146, (13, 148, 136, 255), (204, 251, 241, 255))
d.rectangle([C - 12, C - 34, C + 12, C + 38], fill=(240, 253, 250, 255))
d.rectangle([C - 34, C - 10, C + 34, C + 14], fill=(240, 253, 250, 255))
save("bodyguard_shield", img)

# 8. assassin_crosshair
img, d = base_badge((56, 8, 20), (244, 63, 94), (244, 63, 94))
d.ellipse([66, 66, 190, 190], outline=(254, 205, 211, 255), width=10)
d.ellipse([104, 104, 152, 152], outline=(244, 63, 94, 255), width=8)
d.line([(C, 42), (C, 96)], fill=(255, 255, 255, 255), width=10)
d.line([(C, 160), (C, 214)], fill=(255, 255, 255, 255), width=10)
d.line([(42, C), (96, C)], fill=(255, 255, 255, 255), width=10)
d.line([(160, C), (214, C)], fill=(255, 255, 255, 255), width=10)
d.ellipse([C - 8, C - 8, C + 8, C + 8], fill=(250, 204, 21, 255))
save("assassin_crosshair", img)

# 9. false_commander
img, d = base_badge((48, 14, 58), (192, 132, 252), (239, 68, 68))
draw_star(d, C, C, 74, 32, 5, (192, 132, 252, 255), (250, 232, 255, 255), 5)
d.line([(68, 68), (188, 188)], fill=(239, 68, 68, 255), width=14)
save("false_commander", img)

# 10. deep_cover
img, d = base_badge((24, 28, 44), (148, 163, 184), (99, 102, 241))
d.ellipse([54, 88, 202, 168], outline=(226, 232, 240, 255), width=10)
d.ellipse([102, 102, 154, 154], fill=(99, 102, 241, 255), outline=(255, 255, 255, 255), width=5)
d.ellipse([118, 118, 138, 138], fill=(15, 23, 42, 255))
save("deep_cover", img)

# 11. blind_spy
img, d = base_badge((54, 18, 14), (251, 146, 60), (239, 68, 68))
d.ellipse([54, 92, 202, 164], outline=(254, 215, 170, 255), width=10)
d.line([(62, 186), (194, 70)], fill=(239, 68, 68, 255), width=16)
save("blind_spy", img)

# 12. skull_alert
img, d = base_badge((58, 10, 14), (239, 68, 68), (250, 204, 21))
tri = [(C, 54), (204, 190), (52, 190)]
d.polygon(tri, fill=(239, 68, 68, 255))
d.line(tri + [tri[0]], fill=(254, 240, 138, 255), width=10, joint="curve")
d.rectangle([C - 10, 96, C + 10, 148], fill=(255, 255, 255, 255))
d.ellipse([C - 11, 158, C + 11, 180], fill=(255, 255, 255, 255))
save("skull_alert", img)

print("Generated 12 HD OLED icons in", OUT)
