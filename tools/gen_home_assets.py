#!/usr/bin/env python3
"""Gera todos os assets exatos da HOME APROVADA (HOME_APROVADA.md — Master 1920x1080)
em native/romfs/ui/icons/ usando:
  - rsvg-convert diretamente sobre os 15 SVGs exatos da secao 5 (em 2x)
  - Formulas exatas de degrade, vinheta, grade 66x66, halo dourado/verde, brilho
    diagonal 115deg, sombra/glow de selecao e titulo metalico A RESISTENCIA.
"""
import math
import os
import subprocess
import tempfile
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(ROOT, "native", "romfs", "ui", "icons")
FONT_SAIRA_800 = os.path.join(ROOT, "native", "romfs", "fonts", "SairaCondensed-ExtraBold.ttf")
os.makedirs(OUT_DIR, exist_ok=True)


def rasterize_svg(svg_code: str, out_name: str, w: int, h: int):
    full_svg = f'<?xml version="1.0" encoding="UTF-8"?>\n{svg_code}'
    if 'xmlns=' not in full_svg:
        full_svg = full_svg.replace('<svg ', '<svg xmlns="http://www.w3.org/2000/svg" ', 1)
    out_path = os.path.join(OUT_DIR, out_name)
    with tempfile.NamedTemporaryFile("w", suffix=".svg", delete=False, encoding="utf-8") as tf:
        tf.write(full_svg)
        tmp_svg = tf.name
    try:
        subprocess.run(
            ["rsvg-convert", "-w", str(w), "-h", str(h), "-o", out_path, tmp_svg],
            check=True,
        )
    finally:
        os.unlink(tmp_svg)


def generate_all_svgs():
    # Exatamente os SVGs da Secao 5 de HOME_APROVADA.md, em 2x do tamanho de exibicao
    svgs = [
        # Emblemas principais (230x230 -> 460x460)
        ("emblem_new.png", 460, 460,
         '<svg viewBox="0 0 160 160" fill="none" stroke="#5DB9FF" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"><path d="M80 18l46 16v38c0 34-20 56-46 70-26-14-46-36-46-70V34z"/><path d="M80 52v52M58 72h44"/></svg>'),
        ("emblem_continue.png", 460, 460,
         '<svg viewBox="0 0 160 160" fill="none" stroke="#F6D588" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"><path d="M34 58a52 52 0 1 1-6 34"/><path d="M26 34v26h26"/><path d="M80 52v30l22 14"/></svg>'),
        # Emblemas secundarios (104x104 -> 208x208)
        ("emblem_rules.png", 208, 208,
         '<svg viewBox="0 0 160 160" fill="none" stroke="#E8EEF6" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"><path d="M80 42c-14-10-32-13-50-10v88c18-3 36 0 50 10 14-10 32-13 50-10V32c-18-3-36 0-50 10z"/><path d="M80 42v88"/></svg>'),
        ("emblem_settings.png", 208, 208,
         '<svg viewBox="0 0 160 160" fill="none" stroke="#5DB9FF" stroke-width="8" stroke-linecap="round"><path d="M34 52h92M34 108h92"/><circle cx="58" cy="52" r="14" fill="#0B1B2C"/><circle cx="102" cy="108" r="14" fill="#0B1B2C"/></svg>'),
        ("emblem_update.png", 208, 208,
         '<svg viewBox="0 0 160 160" fill="none" stroke="#F6D588" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"><path d="M126 80a46 46 0 1 1-13.5-32.5"/><path d="M127 26v24h-24"/><path d="M80 58v34M66 78l14 14 14-14"/></svg>'),
        # Mini-icones (28x28 / 26x26 / 22x22 -> 56x56 / 52x52 / 44x44)
        ("mini_play.png", 56, 56,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#E8B33C" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M7 4.5v15l13-7.5z" fill="#E8B33C" stroke="none"/></svg>'),
        ("mini_tv.png", 56, 56,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#5DB9FF" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="6" width="18" height="12" rx="2"/><path d="M9 21h6"/></svg>'),
        ("mini_users.png", 56, 56,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#5DB9FF" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><circle cx="9" cy="8" r="3.2"/><path d="M3.5 19c.6-3 2.7-4.5 5.5-4.5S13.9 16 14.5 19"/><path d="M16 5.4a3.2 3.2 0 0 1 0 5.9M17.8 14.8c1.6.7 2.5 2.1 2.8 4.2"/></svg>'),
        ("mini_flag.png", 56, 56,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#E8B33C" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M5 21V4"/><path d="M5 4h12l-2.5 4L17 12H5" fill="rgba(232,179,60,.25)"/></svg>'),
        ("mini_book.png", 44, 44,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#E8EEF6" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M12 6c-2-1.4-4.5-1.8-7-1.5v13c2.5-.3 5 .1 7 1.5 2-1.4 4.5-1.8 7-1.5v-13c-2.5-.3-5 .1-7 1.5z"/><path d="M12 6v13"/></svg>'),
        ("mini_sliders.png", 44, 44,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#5DB9FF" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M4 8h16M4 16h16"/><circle cx="9" cy="8" r="2.4" fill="#0B1B2C"/><circle cx="15" cy="16" r="2.4" fill="#0B1B2C"/></svg>'),
        ("mini_download.png", 44, 44,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#F6D588" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M12 4v11M7 11l5 5 5-5"/><path d="M5 20h14"/></svg>'),
        # Rodape generico por posicao (62x62 -> 124x124)
        ("footer_choose.png", 124, 124,
         '<svg viewBox="0 0 64 64"><circle cx="32" cy="32" r="27" fill="none" stroke="#8A94A6" stroke-width="3"/><circle cx="32" cy="32" r="19" fill="#16263A" stroke="#F0F6FC" stroke-width="3"/><circle cx="32" cy="32" r="10" fill="none" stroke="#F0F6FC" stroke-width="3"/><path d="M32 5l-5 7h10zM32 59l-5-7h10zM5 32l7-5v10zM59 32l-7-5v10z" fill="#E8B33C"/></svg>'),
        ("footer_open.png", 124, 124,
         '<svg viewBox="0 0 64 64"><circle cx="32" cy="13" r="8" fill="none" stroke="#8A94A6" stroke-width="3"/><circle cx="32" cy="51" r="8" fill="none" stroke="#8A94A6" stroke-width="3"/><circle cx="13" cy="32" r="8" fill="none" stroke="#8A94A6" stroke-width="3"/><circle cx="51" cy="32" r="11" fill="#F0F6FC"/></svg>'),
        ("footer_exit.png", 124, 124,
         '<svg viewBox="0 0 64 64"><circle cx="32" cy="13" r="8" fill="none" stroke="#8A94A6" stroke-width="3"/><circle cx="32" cy="51" r="11" fill="#F0F6FC"/><circle cx="13" cy="32" r="8" fill="none" stroke="#8A94A6" stroke-width="3"/><circle cx="51" cy="32" r="8" fill="none" stroke="#8A94A6" stroke-width="3"/></svg>'),
    ]
    for name, w, h, code in svgs:
        rasterize_svg(code, name, w, h)


def generate_background():
    """Fundo 1920x1080 fiel a .stage + .stage::before do HTML aprovado."""
    W, H = 1920, 1080
    im = Image.new("RGB", (W, H))
    px = im.load()
    for y in range(H):
        ty = y / float(H - 1)
        br = 17.0 + (5.0 - 17.0) * ty
        bg = 25.0 + (9.0 - 25.0) * ty
        bb = 38.0 + (16.0 - 38.0) * ty
        # Radial top blue glow: 1350x630 at (960, -180), alpha 0.13 -> 0 at 0.65
        dy_top = (y - (-180.0)) / 630.0
        dy_top2 = dy_top * dy_top
        # Radial bottom vignette: 1800x1050 at (960, 1242), alpha 0.55 -> 0 at 0.60
        dy_bot = (y - (1.15 * H)) / 1050.0
        dy_bot2 = dy_bot * dy_bot
        on_hgrid = (y % 66 == 0)
        for x in range(W):
            r, g, b = br, bg, bb
            dx_top = (x - 960.0) / 1350.0
            d_top = math.sqrt(dx_top * dx_top + dy_top2)
            if d_top < 0.65:
                a = 0.13 * (1.0 - d_top / 0.65)
                r = r * (1.0 - a) + 46.0 * a
                g = g * (1.0 - a) + 155.0 * a
                b = b * (1.0 - a) + 255.0 * a
            dx_bot = (x - 960.0) / 1800.0
            d_bot = math.sqrt(dx_bot * dx_bot + dy_bot2)
            if d_bot < 0.60:
                a = 0.55 * (1.0 - d_bot / 0.60)
                r *= (1.0 - a)
                g *= (1.0 - a)
                b *= (1.0 - a)
            if on_hgrid or (x % 66 == 0):
                ga = 0.028
                r = r * (1.0 - ga) + 255.0 * ga
                g = g * (1.0 - ga) + 255.0 * ga
                b = b * (1.0 - ga) + 255.0 * ga
            px[x, y] = (int(r + 0.5), int(g + 0.5), int(b + 0.5))
    im.save(os.path.join(OUT_DIR, "bg_home_1080p.png"), "PNG", optimize=True)


def generate_metallic_title():
    """Titulo 'A RESISTENCIA' em Saira Condensed 800, 68px, letter-spacing 7px,
    degrade metalico #FFFFFF 30% -> #B9C4D4 62% -> #888888 100%, sombra 3px, acento inteiro."""
    S = 2
    text = "A RESISTÊNCIA"
    font = ImageFont.truetype(FONT_SAIRA_800, 68 * S)
    spacing = 7 * S

    # Mede cada caractere com letter-spacing exato
    tmp = ImageDraw.Draw(Image.new("RGBA", (10, 10)))
    widths = [tmp.textlength(ch, font=font) for ch in text]
    total_w = int(math.ceil(sum(widths) + spacing * (len(text) - 1)))
    pad_x = 24 * S
    W = total_w + 2 * pad_x
    H = 110 * S

    # Mascara de texto em alta resolucao (com padding superior generoso para o acento ^)
    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    cx = float(pad_x)
    y_draw = 18 * S
    for ch, cw in zip(text, widths):
        md.text((cx, y_draw), ch, font=font, fill=255)
        cx += cw + spacing

    # Encontra caixa real do glifo para mapear stops 30% / 62% / 100% exatamente na altura do texto
    bbox = mask.getbbox()
    y0, y1 = bbox[1], bbox[3]
    span = max(1, y1 - y0)

    grad = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gp = grad.load()
    for y in range(y0, y1 + 1):
        t = (y - y0) / float(span)
        if t <= 0.30:
            col = (255, 255, 255)
        elif t <= 0.62:
            u = (t - 0.30) / 0.32
            col = (
                int(round(255 + (185 - 255) * u)),
                int(round(255 + (196 - 255) * u)),
                int(round(255 + (212 - 255) * u)),
            )
        else:
            u = (t - 0.62) / 0.38
            col = (
                int(round(185 + (136 - 185) * u)),
                int(round(196 + (136 - 196) * u)),
                int(round(212 + (136 - 212) * u)),
            )
        for x in range(W):
            gp[x, y] = col + (255,)

    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    # drop-shadow(0 3px 0 rgba(2,5,10,.85))
    sh = Image.new("RGBA", (W, H), (2, 5, 10, 217))
    out.paste(sh, (0, 3 * S), mask)
    out.paste(grad, (0, 0), mask)
    out = out.resize((W // S, H // S), Image.Resampling.LANCZOS)
    out.save(os.path.join(OUT_DIR, "title_a_resistencia.png"), "PNG", optimize=True)
    print(f"title_a_resistencia.png: {out.size}")


def generate_art_panel(w, h, radius, top_rgb, bot_rgb, line_rgb, ring_diam, filename):
    """Faixa esquerda do card com cantos esquerdos arredondados perfeitos, degrade vertical,
    circulo decorativo 3px rgba(255,255,255,.09) e linha interna direita de 4px."""
    S = 2
    W, H = w * S, h * S
    R = radius * S
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))

    grad = Image.new("RGBA", (W, H))
    px = grad.load()
    for y in range(H):
        t = y / float(H - 1)
        r = int(round(top_rgb[0] + (bot_rgb[0] - top_rgb[0]) * t))
        g = int(round(top_rgb[1] + (bot_rgb[1] - top_rgb[1]) * t))
        b = int(round(top_rgb[2] + (bot_rgb[2] - top_rgb[2]) * t))
        for x in range(W):
            px[x, y] = (r, g, b, 255)

    # Circulo decorativo central 3px rgba(255,255,255,.09)
    ring_layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    rd = ImageDraw.Draw(ring_layer)
    rr = (ring_diam * S) // 2
    cx, cy = W // 2, H // 2
    rd.ellipse((cx - rr, cy - rr, cx + rr, cy + rr), outline=(255, 255, 255, 23), width=3 * S)
    grad = Image.alpha_composite(grad, ring_layer)

    # Linha interna direita de 4px
    ld = ImageDraw.Draw(grad)
    ld.rectangle((W - 4 * S, 0, W, H), fill=line_rgb + (255,))

    # Mascara arredondada SO no lado esquerdo (cantos direitos retos, colados no texto)
    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    md.rounded_rectangle((0, 0, W + R, H - 1), radius=R, fill=255)
    im.paste(grad, (0, 0), mask)

    out = im.resize((w, h), Image.Resampling.LANCZOS)
    out.save(os.path.join(OUT_DIR, filename), "PNG", optimize=True)


def generate_selection_glow(w, h, radius, filename):
    """Sombra escura + brilho dourado externo (0 38px 76px rgba(0,0,0,.66) + 0 0 46px rgba(246,213,136,.30))
    pre-desfocado para ficar 100% identico ao browser a 60 FPS sem shader."""
    pad = 64
    W, H = w + pad * 2, h + pad * 2
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))

    # 1. Sombra escura deslocada para baixo
    sh = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sh)
    sd.rounded_rectangle((pad, pad + 26, pad + w, pad + h + 26), radius=radius, fill=(0, 0, 0, 170))
    sh = sh.filter(ImageFilter.GaussianBlur(radius=28))
    im = Image.alpha_composite(im, sh)

    # 2. Brilho dourado #F6D588 ao redor do card
    gl = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(gl)
    gd.rounded_rectangle((pad - 2, pad - 2, pad + w + 2, pad + h + 2), radius=radius + 2, fill=(246, 213, 136, 108))
    gl = gl.filter(ImageFilter.GaussianBlur(radius=22))
    im = Image.alpha_composite(im, gl)

    # Reduz 50% (GPU escala suavemente o blur com filtro bilinear -> textura leve!)
    im = im.resize((W // 2, H // 2), Image.Resampling.LANCZOS)
    im.save(os.path.join(OUT_DIR, filename), "PNG", optimize=True)


def generate_selection_sheen(w, h, radius, filename):
    """Degrade dourado diagonal 115deg sobre o card selecionado:
    rgba(246,213,136,.30) 0%, rgba(246,213,136,.06) 42%, transparent 68%."""
    # Gera em meia resolucao (suave na GPU, textura minúscula)
    sw, sh, sr = w // 2, h // 2, radius // 2
    im = Image.new("RGBA", (sw, sh), (0, 0, 0, 0))
    px = im.load()
    # Vetor unitario para CSS 115deg (0deg = cima, 90deg = direita, 115deg = direita-baixo)
    rad = math.radians(115.0)
    dx = math.sin(rad)
    dy = -math.cos(rad)
    # Comprimento da linha do gradiente CSS: |w*sin| + |h*cos|
    L = abs(sw * dx) + abs(sh * dy)
    cx, cy = sw * 0.5, sh * 0.5
    for y in range(sh):
        for x in range(sw):
            proj = (x - cx) * dx + (y - cy) * dy
            t = (proj / L) + 0.5
            if t <= 0.0:
                a = 0.30
            elif t <= 0.42:
                a = 0.30 + (0.06 - 0.30) * (t / 0.42)
            elif t <= 0.68:
                a = 0.06 * (1.0 - (t - 0.42) / 0.26)
            else:
                a = 0.0
            if a > 0.0:
                px[x, y] = (246, 213, 136, int(round(a * 255)))
    mask = Image.new("L", (sw, sh), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, sw - 1, sh - 1), radius=sr, fill=255)
    out = Image.new("RGBA", (sw, sh), (0, 0, 0, 0))
    out.paste(im, (0, 0), mask)
    out.save(os.path.join(OUT_DIR, filename), "PNG", optimize=True)


def generate_dots_and_pill():
    # Pontinho dourado com halo + glow (capsula de versao)
    S = 72
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    gl = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(gl).ellipse((26, 26, 46, 46), fill=(232, 179, 60, 170))
    gl = gl.filter(ImageFilter.GaussianBlur(radius=9))
    im = Image.alpha_composite(im, gl)
    d = ImageDraw.Draw(im)
    d.ellipse((16, 16, 56, 56), fill=(232, 179, 60, 48))
    d.ellipse((26, 26, 46, 46), fill=(232, 179, 60, 255))
    im.resize((36, 36), Image.Resampling.LANCZOS).save(os.path.join(OUT_DIR, "dot_gold_glow.png"), "PNG", optimize=True)

    # Bolinha verde 16x16 com halo 6px (Partida salva no Continuar)
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse((8, 8, 64, 64), fill=(47, 191, 113, 46))
    d.ellipse((20, 20, 52, 52), fill=(47, 191, 113, 255))
    im.resize((36, 36), Image.Resampling.LANCZOS).save(os.path.join(OUT_DIR, "dot_green_glow.png"), "PNG", optimize=True)

    # Fundo degradê da capsula de versao (rgba(58,47,22,.55) -> rgba(17,25,38,.85) sobre #060B11)
    PW, PH = 260, 64
    pim = Image.new("RGBA", (PW, PH), (0, 0, 0, 0))
    grad = Image.new("RGBA", (PW, PH))
    gpx = grad.load()
    for y in range(PH):
        t = y / float(PH - 1)
        # Misturado sobre #060B11
        r = int(round((58 * 0.55 + 6 * 0.45) * (1 - t) + (17 * 0.85 + 6 * 0.15) * t))
        g = int(round((47 * 0.55 + 11 * 0.45) * (1 - t) + (25 * 0.85 + 11 * 0.15) * t))
        b = int(round((22 * 0.55 + 17 * 0.45) * (1 - t) + (38 * 0.85 + 17 * 0.15) * t))
        for x in range(PW):
            gpx[x, y] = (r, g, b, 245)
    mask = Image.new("L", (PW, PH), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, PW - 1, PH - 1), radius=31, fill=255)
    pim.paste(grad, (0, 0), mask)
    ImageDraw.Draw(pim).rounded_rectangle((1, 1, PW - 2, PH - 2), radius=31, outline=(232, 179, 60, 115), width=2)
    pim.save(os.path.join(OUT_DIR, "pill_version_bg.png"), "PNG", optimize=True)

    # Fundo degradê do popup de atualizacao (760x380, 160deg #1B2B42 -> #0B1624, raio 42, borda 4px #F6D588)
    BW, BH = 760, 390
    pad = 56
    TW, TH = BW + pad * 2, BH + pad * 2
    pop = Image.new("RGBA", (TW, TH), (0, 0, 0, 0))
    sh = Image.new("RGBA", (TW, TH), (0, 0, 0, 0))
    ImageDraw.Draw(sh).rounded_rectangle((pad, pad + 20, pad + BW, pad + BH + 20), radius=42, fill=(0, 0, 0, 180))
    sh = sh.filter(ImageFilter.GaussianBlur(radius=28))
    pop = Image.alpha_composite(pop, sh)
    gl = Image.new("RGBA", (TW, TH), (0, 0, 0, 0))
    ImageDraw.Draw(gl).rounded_rectangle((pad, pad, pad + BW, pad + BH), radius=42, fill=(246, 213, 136, 95))
    gl = gl.filter(ImageFilter.GaussianBlur(radius=22))
    pop = Image.alpha_composite(pop, gl)

    box = Image.new("RGBA", (BW, BH))
    bpx = box.load()
    rad = math.radians(160.0)
    dx, dy = math.sin(rad), -math.cos(rad)
    L = abs(BW * dx) + abs(BH * dy)
    for y in range(BH):
        for x in range(BW):
            t = max(0.0, min(1.0, ((x - BW * 0.5) * dx + (y - BH * 0.5) * dy) / L + 0.5))
            r = int(round(27 + (11 - 27) * t))
            g = int(round(43 + (22 - 43) * t))
            b = int(round(66 + (36 - 66) * t))
            bpx[x, y] = (r, g, b, 255)
    bmask = Image.new("L", (BW, BH), 0)
    ImageDraw.Draw(bmask).rounded_rectangle((0, 0, BW - 1, BH - 1), radius=42, fill=255)
    box_r = Image.new("RGBA", (BW, BH), (0, 0, 0, 0))
    box_r.paste(box, (0, 0), bmask)
    ImageDraw.Draw(box_r).rounded_rectangle((2, 2, BW - 3, BH - 3), radius=40, outline=(246, 213, 136, 255), width=4)
    pop.paste(box_r, (pad, pad), box_r)
    pop.resize((TW // 2, TH // 2), Image.Resampling.LANCZOS).save(os.path.join(OUT_DIR, "popup_update_bg.png"), "PNG", optimize=True)


def generate_card_frame(w, h, radius, border_w, border_rgb, filename):
    """Moldura completa do card (#111926 + borda unica 4px #737373 ou 6px #F6D588)
    em PNG 2x anti-aliased — elimina qualquer fresta de triangulacao em 720p/1080p."""
    S = 2
    W, H = w * S, h * S
    R = radius * S
    BW = border_w * S
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((0, 0, W - 1, H - 1), radius=R, fill=(17, 25, 38, 255),
                        outline=border_rgb + (255,), width=BW)
    im.resize((w, h), Image.Resampling.LANCZOS).save(os.path.join(OUT_DIR, filename), "PNG", optimize=True)


def generate_card_border_only(w, h, radius, border_w, border_rgb, filename):
    """Apenas a borda arredondada (interior transparente) para desenhar ACIMA da arte esquerda."""
    S = 2
    W, H = w * S, h * S
    R = radius * S
    BW = border_w * S
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((0, 0, W - 1, H - 1), radius=R, outline=border_rgb + (255,), width=BW)
    im.resize((w, h), Image.Resampling.LANCZOS).save(os.path.join(OUT_DIR, filename), "PNG", optimize=True)


def generate_dim_veil(w, h, radius, filename):
    """Veu escuro arredondado uniforme (sem linhas internas) para cards nao selecionados."""
    sw, sh, sr = w // 2, h // 2, radius // 2
    im = Image.new("RGBA", (sw, sh), (0, 0, 0, 0))
    ImageDraw.Draw(im).rounded_rectangle((0, 0, sw - 1, sh - 1), radius=sr, fill=(5, 9, 16, 62))
    im.save(os.path.join(OUT_DIR, filename), "PNG", optimize=True)


def generate_popup_buttons():
    """Botoes em capsula 999px do popup 'Atualizar o jogo?' em PNG 2x (zero frestas)."""
    S = 2
    w, h = 220, 74
    W, H = w * S, h * S
    R = (H - 1) // 2
    specs = [
        ("btn_popup_cancel.png",        (16, 30, 48, 255),   (115, 115, 115, 255), 3),
        ("btn_popup_cancel_focus.png",  (26, 45, 70, 255),   (246, 213, 136, 255), 4),
        ("btn_popup_confirm.png",       (232, 179, 60, 255), (232, 179, 60, 255),  3),
        ("btn_popup_confirm_focus.png", (232, 179, 60, 255), (255, 255, 255, 255), 4),
    ]
    for fn, fill_rgba, border_rgba, bw in specs:
        im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        d.rounded_rectangle((0, 0, W - 1, H - 1), radius=R, fill=fill_rgba,
                            outline=border_rgba, width=bw * S)
        im.resize((w, h), Image.Resampling.LANCZOS).save(os.path.join(OUT_DIR, fn), "PNG", optimize=True)


if __name__ == "__main__":
    generate_all_svgs()
    generate_background()
    generate_metallic_title()
    # Paineis de arte da esquerda (inset de 4px dentro da borda, raio interno 40/34)
    generate_art_panel(360, 520, 44, (12, 58, 102), (7, 31, 56), (46, 155, 255), 300, "art_new.png")
    generate_art_panel(360, 520, 44, (58, 47, 22), (30, 24, 11), (232, 179, 60), 300, "art_continue.png")
    generate_art_panel(196, 196, 38, (38, 42, 49), (21, 24, 29), (138, 148, 166), 140, "art_rules.png")
    generate_art_panel(196, 196, 38, (23, 48, 74), (11, 27, 44), (93, 185, 255), 140, "art_settings.png")
    generate_art_panel(196, 196, 38, (42, 52, 68), (20, 27, 38), (246, 213, 136), 140, "art_update.png")
    # Fundos + bordas unicas perfeitas (zero fresta de triangulacao em 720p/1080p)
    generate_card_frame(827, 520, 44, 0, (115, 115, 115), "card_fill_primary.png")
    generate_card_frame(1680, 520, 44, 0, (115, 115, 115), "card_fill_primary_single.png")
    generate_card_frame(542, 196, 38, 0, (115, 115, 115), "card_fill_secondary.png")
    generate_card_border_only(827, 520, 44, 4, (115, 115, 115), "border_primary.png")
    generate_card_border_only(827, 520, 44, 6, (246, 213, 136), "border_primary_sel.png")
    generate_card_border_only(1680, 520, 44, 4, (115, 115, 115), "border_primary_single.png")
    generate_card_border_only(1680, 520, 44, 6, (246, 213, 136), "border_primary_single_sel.png")
    generate_card_border_only(542, 196, 38, 4, (115, 115, 115), "border_secondary.png")
    generate_card_border_only(542, 196, 38, 6, (246, 213, 136), "border_secondary_sel.png")
    generate_dim_veil(827, 520, 44, "dim_primary.png")
    generate_dim_veil(1680, 520, 44, "dim_primary_single.png")
    generate_dim_veil(542, 196, 38, "dim_secondary.png")
    # Glows externos + sheen diagonal 115deg da selecao
    generate_selection_glow(827, 520, 44, "glow_primary.png")
    generate_selection_glow(1680, 520, 44, "glow_primary_single.png")
    generate_selection_glow(542, 196, 38, "glow_secondary.png")
    generate_selection_sheen(827, 520, 44, "sheen_primary.png")
    generate_selection_sheen(1680, 520, 44, "sheen_primary_single.png")
    generate_selection_sheen(542, 196, 38, "sheen_secondary.png")
    generate_dots_and_pill()
    generate_popup_buttons()
    print("Todos os assets da HOME APROVADA gerados em", OUT_DIR)
