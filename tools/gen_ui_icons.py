#!/usr/bin/env python3
"""Gera icones PNG 4x supersampled (128x128 botoes Switch + 256x256 emblemas da Home)
fieis a assets/figma/icone_botoes.png e rodape.png, com cores por posicao:
  A = #2FBF71 (verde), B = #FF2E31 (vermelho), X = #2E9BFF (azul), Y = #E8B33C (dourado).
"""
import math
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(ROOT, "native", "romfs", "ui", "icons")
FONT_BOLD = os.path.join(ROOT, "native", "romfs", "fonts", "SairaCondensed-ExtraBold.ttf")

os.makedirs(OUT_DIR, exist_ok=True)

WHITE = (240, 246, 252, 255)   # #F0F6FC (exato de icone_botoes.png)
DARK  = (6, 11, 17, 255)       # #060B11 (exato de rodape.png)
GREEN = (47, 191, 113, 255)    # #2FBF71 (A)
RED   = (255, 46, 49, 255)     # #FF2E31 (B)
BLUE  = (46, 155, 255, 255)    # #2E9BFF (X)
GOLD  = (232, 179, 60, 255)    # #E8B33C (Y)


def save_aa(img, name, out_size):
    out = img.resize(out_size, Image.Resampling.LANCZOS)
    path = os.path.join(OUT_DIR, name)
    out.save(path, "PNG", optimize=True)


def draw_diamond(active_pos, active_color, filename):
    """Losango de 4 botoes identico a assets/figma/rodape.png e icone_botoes.png.
    active_pos: 'right' (A), 'bottom' (B), 'top' (X), 'left' (Y).
    Posicao importa, nao a letra: o circulo ativo e solido colorido, os outros 3 sao aneis vazados #F0F6FC.
    """
    S = 512
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cx, cy = S // 2, S // 2
    dist = 136
    r_hollow = 68
    r_solid = 76
    ring_w = 13

    positions = {
        "top":    (cx, cy - dist),
        "bottom": (cx, cy + dist),
        "left":   (cx - dist, cy),
        "right":  (cx + dist, cy),
    }
    for pos, (x, y) in positions.items():
        if pos == active_pos:
            # Sutil brilho externo + circulo solido vibrante
            d.ellipse((x - r_solid - 8, y - r_solid - 8, x + r_solid + 8, y + r_solid + 8),
                      fill=(active_color[0], active_color[1], active_color[2], 65))
            d.ellipse((x - r_solid, y - r_solid, x + r_solid, y + r_solid), fill=active_color)
        else:
            d.ellipse((x - r_hollow, y - r_hollow, x + r_hollow, y + r_hollow),
                      outline=WHITE, width=ring_w)
    save_aa(im, filename, (128, 128))


def draw_dpad(filename):
    """D-Pad de 4 circulos com setas triangulares escuras — identico a rodape.png / icone_botoes.png."""
    S = 512
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cx, cy = S // 2, S // 2
    dist = 136
    r = 72

    dirs = [
        (cx, cy - dist, [(0, -34), (-32, 22), (32, 22)]),   # up
        (cx, cy + dist, [(0, 34), (-32, -22), (32, -22)]),  # down
        (cx - dist, cy, [(-34, 0), (22, -32), (22, 32)]),   # left
        (cx + dist, cy, [(34, 0), (-22, -32), (-22, 32)]),  # right
    ]
    for x, y, tri in dirs:
        d.ellipse((x - r, y - r, x + r, y + r), fill=WHITE)
        poly = [(x + dx, y + dy) for dx, dy in tri]
        d.polygon(poly, fill=DARK)
    save_aa(im, filename, (128, 128))


def draw_shoulder(label, side, filename):
    """Ombros L / R / ZL / ZR / SL / SR no formato curvado de icone_botoes.png."""
    W, H = 640, 384
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    pad = 24
    # Corpo arredondado com curvatura mais acentuada no canto externo (igual botao_l / botao_r)
    d.rounded_rectangle((pad, pad, W - pad, H - pad), radius=96, fill=WHITE)
    # Suavizar o canto interno para parecer ombro real do Switch
    if side == "left":
        d.rounded_rectangle((W // 2, pad, W - pad, H - pad), radius=28, fill=WHITE)
    else:
        d.rounded_rectangle((pad, pad, W // 2, H - pad), radius=28, fill=WHITE)

    fsize = 245 if len(label) == 1 else 205
    font = ImageFont.truetype(FONT_BOLD, fsize)
    bbox = d.textbbox((0, 0), label, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    tx = (W - tw) // 2 - bbox[0]
    ty = (H - th) // 2 - bbox[1]
    d.text((tx, ty), label, font=font, fill=DARK)
    save_aa(im, filename, (160, 96))


def draw_plus_minus(is_plus, filename):
    S = 512
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cx, cy = S // 2, S // 2
    arm = 160
    thick = 64
    d.rounded_rectangle((cx - arm, cy - thick // 2, cx + arm, cy + thick // 2), radius=14, fill=WHITE)
    if is_plus:
        d.rounded_rectangle((cx - thick // 2, cy - arm, cx + thick // 2, cy + arm), radius=14, fill=WHITE)
    save_aa(im, filename, (128, 128))


def draw_home_emblems():
    """Emblemas vetoriais limpos (256x256, 4x supersampled) para os cards da Home."""
    S = 512
    cx, cy = S // 2, S // 2

    # 1. Continuar (dourado #E8B33C — anel tatico de retomada + ponteiro/play)
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse((56, 56, S - 56, S - 56), fill=(232, 179, 60, 26), outline=(232, 179, 60, 90), width=6)
    d.arc((106, 106, S - 106, S - 106), start=-55, end=250, fill=GOLD, width=28)
    # Ponta da seta no arco (relogio/retomar)
    d.polygon([(126, 124), (194, 106), (168, 172)], fill=GOLD)
    # Triangulo Play central
    d.polygon([(224, 186), (336, 256), (224, 326)], fill=(255, 244, 214, 255))
    save_aa(im, "home_continue.png", (256, 256))

    # 2. Nova Partida (azul resistencia #2E9BFF — escudo tatical com estrela)
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse((56, 56, S - 56, S - 56), fill=(46, 155, 255, 28), outline=(46, 155, 255, 95), width=6)
    shield = [
        (cx, 102), (382, 146), (370, 284),
        (332, 356), (cx, 412), (180, 356),
        (142, 284), (130, 146)
    ]
    d.polygon(shield, fill=(46, 155, 255, 58), outline=BLUE)
    d.line(shield + [shield[0]], fill=BLUE, width=22, joint="curve")
    # Estrela de 5 pontas no centro do escudo
    pts = []
    for k in range(10):
        ang = -math.pi / 2 + k * math.pi / 5
        rr = 74 if k % 2 == 0 else 32
        pts.append((cx + rr * math.cos(ang), cy + 4 + rr * math.sin(ang)))
    d.polygon(pts, fill=(235, 246, 255, 255))
    save_aa(im, "home_new_game.png", (256, 256))

    # 3. Modo Tabuleiro (verde #2FBF71 — mesa tatica com 5 fichas de missao e jogadores)
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse((56, 56, S - 56, S - 56), fill=(47, 191, 113, 26), outline=(47, 191, 113, 95), width=6)
    # Moldura do Switch/Tabuleiro deitado
    d.rounded_rectangle((112, 164, 400, 348), radius=34, fill=(47, 191, 113, 48), outline=GREEN, width=20)
    # 5 circulos de missao no centro
    for i in range(5):
        mx = 158 + i * 49
        col = GREEN if i < 2 else (RED if i == 2 else (210, 245, 226, 210))
        d.ellipse((mx - 15, cy - 15, mx + 15, cy + 15), fill=col)
    # 6 marcadores de jogadores ao redor da mesa
    for mx in (176, cx, 336):
        d.rounded_rectangle((mx - 22, 120, mx + 22, 146), radius=10, fill=(220, 252, 231, 230))
        d.rounded_rectangle((mx - 22, 366, mx + 22, 392), radius=10, fill=(220, 252, 231, 230))
    save_aa(im, "home_board.png", (256, 256))

    # 4. Regras e Ajustes (grafite/prata — livro aberto + marcador)
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    silver = (226, 232, 240, 255)
    d.ellipse((56, 56, S - 56, S - 56), fill=(203, 213, 225, 22), outline=(148, 163, 184, 90), width=6)
    # Pagina esquerda e direita
    d.rounded_rectangle((116, 152, 250, 362), radius=20, fill=(226, 232, 240, 38), outline=silver, width=18)
    d.rounded_rectangle((262, 152, 396, 362), radius=20, fill=(226, 232, 240, 38), outline=silver, width=18)
    # Linhas de texto internas
    for y in (204, 246, 288):
        d.rounded_rectangle((146, y, 222, y + 16), radius=8, fill=(226, 232, 240, 210))
        d.rounded_rectangle((290, y, 366, y + 16), radius=8, fill=(226, 232, 240, 210))
    # Marcador dourado no canto superior direito
    d.polygon([(334, 152), (370, 152), (370, 212), (352, 194), (334, 212)], fill=GOLD)
    save_aa(im, "home_rules.png", (256, 256))


def draw_grad_strip(top_rgb, bot_rgb, filename):
    """Faixa vertical 8x256 interpolada suavemente para decorator: image(... fill) sem shaders."""
    W, H = 8, 256
    im = Image.new("RGBA", (W, H))
    px = im.load()
    for y in range(H):
        t = y / float(H - 1)
        r = int(round(top_rgb[0] + (bot_rgb[0] - top_rgb[0]) * t))
        g = int(round(top_rgb[1] + (bot_rgb[1] - top_rgb[1]) * t))
        b = int(round(top_rgb[2] + (bot_rgb[2] - top_rgb[2]) * t))
        for x in range(W):
            px[x, y] = (r, g, b, 255)
    im.save(os.path.join(OUT_DIR, filename), "PNG", optimize=True)


def draw_rounded_grad_panel(top_rgb, bot_rgb, border_rgb, border_w, radius, filename, size=(256, 256)):
    """Painel vertical com degrade suave e cantos arredondados anti-aliased (4x supersampled)
    para uso via background/ninepatch sem depender de clip-mask ou shader."""
    S = 2
    W, H = size[0] * S, size[1] * S
    R = radius * S
    BW = border_w * S
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))

    # Camada de degrade vertical completo
    grad = Image.new("RGBA", (W, H))
    px = grad.load()
    for y in range(H):
        t = y / float(H - 1)
        r = int(round(top_rgb[0] + (bot_rgb[0] - top_rgb[0]) * t))
        g = int(round(top_rgb[1] + (bot_rgb[1] - top_rgb[1]) * t))
        b = int(round(top_rgb[2] + (bot_rgb[2] - top_rgb[2]) * t))
        for x in range(W):
            px[x, y] = (r, g, b, 255)

    # Mascara arredondada limpa
    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    md.rounded_rectangle((0, 0, W - 1, H - 1), radius=R, fill=255)
    im.paste(grad, (0, 0), mask)

    if border_rgb is not None and BW > 0:
        d = ImageDraw.Draw(im)
        d.rounded_rectangle((0, 0, W - 1, H - 1), radius=R, outline=border_rgb + (255,), width=BW)

    save_aa(im, filename, size)


if __name__ == "__main__":
    draw_diamond("right", GREEN, "btn_a.png")
    draw_diamond("bottom", RED, "btn_b.png")
    draw_diamond("top", BLUE, "btn_x.png")
    draw_diamond("left", GOLD, "btn_y.png")
    draw_dpad("btn_dpad.png")
    draw_shoulder("L", "left", "btn_l.png")
    draw_shoulder("R", "right", "btn_r.png")
    draw_shoulder("ZL", "left", "btn_zl.png")
    draw_shoulder("ZR", "right", "btn_zr.png")
    draw_shoulder("SL", "left", "btn_sl.png")
    draw_shoulder("SR", "right", "btn_sr.png")
    draw_plus_minus(True, "btn_plus.png")
    draw_plus_minus(False, "btn_minus.png")
    draw_home_emblems()
    # Fundo geral (sem borda arredondada -> fill direto)
    draw_grad_strip((17, 25, 38), (5, 9, 16), "grad_bg.png")           # #111926 -> #050910
    # Paineis arredondados com degrade fiel a opcoes_home.png (zero cantos vazando!)
    draw_rounded_grad_panel((17, 25, 38), (8, 13, 22), None, 0, 20, "panel_card.png", (256, 480))
    draw_rounded_grad_panel((54, 45, 24), (36, 29, 15), None, 0, 15, "panel_gold.png", (240, 300))
    draw_rounded_grad_panel((11, 51, 90), (7, 34, 61), None, 0, 15, "panel_blue.png", (240, 300))
    draw_rounded_grad_panel((21, 48, 44), (14, 34, 31), None, 0, 15, "panel_green.png", (240, 300))
    draw_rounded_grad_panel((36, 38, 42), (25, 27, 30), None, 0, 15, "panel_charcoal.png", (240, 300))
    print("Icones e paineis arredondados gerados em", OUT_DIR)
