#!/usr/bin/env python3
"""
Gera 10 retratos originais de agentes fictícios (256x256 RGBA PNG) em estilo
sci-fi/noir de alto contraste OLED para os cards dos jogadores no Nintendo Switch.
"""
import math
import os
from PIL import Image, ImageDraw

OUT_DIR = "/home/antigravity/the-resistance-switch/native/romfs/sprites"
os.makedirs(OUT_DIR, exist_ok=True)

AGENTS = [
    # (accent_rgb, bg_rgb, visor_style, hair_style)
    ((56, 189, 248),  (11, 32, 54),  "visor",   "short"),   # 0: Ciano Tático
    ((244, 114, 182), (46, 15, 36),  "glasses", "long"),    # 1: Rosa Estrategista
    ((52, 211, 153),  (10, 42, 34),  "goggles", "hood"),    # 2: Esmeralda Infiltrador
    ((251, 191, 36),  (48, 34, 10),  "visor",   "spiky"),   # 3: Ouro Comandante
    ((167, 139, 250), (30, 20, 56),  "mono",    "bob"),     # 4: Violeta Hacker
    ((251, 113, 133), (52, 14, 24),  "mask",    "short"),   # 5: Coral Sombra
    ((45, 212, 191),  (10, 42, 46),  "glasses", "slick"),   # 6: Turquesa Analista
    ((251, 146, 60),  (50, 24, 10),  "goggles", "hood"),    # 7: Laranja Operador
    ((129, 140, 248), (18, 22, 56),  "visor",   "bob"),     # 8: Índigo Agente
    ((163, 230, 53),  (24, 44, 12),  "mono",    "spiky"),   # 9: Lima Batedor
]

def draw_agent(idx, accent, bg, visor, hair):
    size = 256
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    # Medalhão circular de fundo com aro neon
    d.ellipse((6, 6, 250, 250), fill=bg + (255,), outline=accent + (255,), width=7)
    d.ellipse((16, 16, 240, 240), outline=(accent[0], accent[1], accent[2], 90), width=2)

    # Linhas sutis de radar no fundo
    for r in (48, 84):
        d.ellipse((128 - r, 118 - r, 128 + r, 118 + r), outline=(255, 255, 255, 18), width=2)

    # Ombros / jaqueta tática (recortados depois pela máscara circular)
    jacket = (18, 26, 42, 255)
    collar = (accent[0], accent[1], accent[2], 230)
    d.pieslice((34, 152, 222, 310), 180, 360, fill=jacket, outline=collar, width=5)
    # Gola V luminosa
    d.polygon([(98, 166), (128, 206), (158, 166), (146, 162), (128, 188), (110, 162)], fill=collar)

    # Pescoço
    skin = (224, 190, 165, 255)
    skin_shade = (188, 150, 126, 255)
    d.rounded_rectangle((112, 138, 144, 174), radius=10, fill=skin_shade)

    # Capuz / cabelo atrás
    dark_hair = (24, 30, 44, 255)
    if hair == "hood":
        d.ellipse((62, 46, 194, 182), fill=(30, 40, 60, 255), outline=accent + (210,), width=4)
    elif hair == "long":
        d.rounded_rectangle((74, 58, 182, 176), radius=36, fill=dark_hair)
    elif hair == "bob":
        d.rounded_rectangle((76, 56, 180, 152), radius=34, fill=dark_hair)

    # Cabeça
    d.ellipse((84, 64, 172, 158), fill=skin, outline=(40, 48, 64, 160), width=2)

    # Cabelo frente
    if hair == "short":
        d.pieslice((80, 56, 176, 124), 185, 355, fill=dark_hair)
    elif hair == "spiky":
        d.polygon([(82, 96), (92, 54), (114, 70), (128, 46), (144, 70), (166, 56), (174, 96)], fill=dark_hair)
    elif hair == "slick":
        d.chord((82, 54, 174, 118), 180, 360, fill=dark_hair)
    elif hair in ("long", "bob"):
        d.chord((82, 58, 174, 114), 180, 360, fill=dark_hair)

    # Acessório tático nos olhos/rosto
    if visor == "visor":
        d.rounded_rectangle((88, 98, 168, 120), radius=8, fill=(10, 18, 30, 255), outline=accent + (255,), width=3)
        d.rectangle((96, 106, 160, 112), fill=accent + (240,))
    elif visor == "glasses":
        d.rounded_rectangle((90, 98, 124, 120), radius=6, fill=(14, 24, 38, 235), outline=accent + (255,), width=3)
        d.rounded_rectangle((132, 98, 166, 120), radius=6, fill=(14, 24, 38, 235), outline=accent + (255,), width=3)
        d.line((124, 108, 132, 108), fill=accent + (255,), width=3)
    elif visor == "goggles":
        d.ellipse((90, 94, 126, 124), fill=(14, 24, 38, 245), outline=accent + (255,), width=4)
        d.ellipse((130, 94, 166, 124), fill=(14, 24, 38, 245), outline=accent + (255,), width=4)
        d.ellipse((100, 102, 116, 116), fill=accent + (200,))
        d.ellipse((140, 102, 156, 116), fill=accent + (200,))
    elif visor == "mono":
        d.ellipse((98, 104, 114, 114), fill=(26, 34, 48, 255))
        d.rounded_rectangle((130, 96, 168, 122), radius=7, fill=(10, 22, 36, 245), outline=accent + (255,), width=3)
        d.ellipse((142, 103, 156, 115), fill=accent + (255,))
    elif visor == "mask":
        d.ellipse((98, 103, 114, 113), fill=(26, 34, 48, 255))
        d.ellipse((142, 103, 158, 113), fill=(26, 34, 48, 255))
        d.polygon([(86, 124), (170, 124), (156, 158), (100, 158)], fill=(20, 28, 44, 255), outline=accent + (255,))

    # Máscara circular limpa para não vazar fora do medalhão
    mask = Image.new("L", (size, size), 0)
    md = ImageDraw.Draw(mask)
    md.ellipse((6, 6, 250, 250), fill=255)
    out = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    out.paste(img, (0, 0), mask)
    # Re-desenha o aro final bem nítido por cima
    od = ImageDraw.Draw(out)
    od.ellipse((6, 6, 250, 250), outline=accent + (255,), width=7)

    path = os.path.join(OUT_DIR, f"agent_{idx}.png")
    out.save(path, "PNG", optimize=True)
    return path

for i, cfg in enumerate(AGENTS):
    p = draw_agent(i, *cfg)
print(f"Generated {len(AGENTS)} agent portrait sprites in {OUT_DIR}")
