#!/usr/bin/env python3
"""Gera 100% dos assets da v0.19.2 (JOGO_COMPLETO_PARA_ANTIGRAVITY.md) em:
  - native/romfs/ui/agents/agente_01.jpg .. agente_18.jpg (500x500 exatos do HTML)
  - native/romfs/ui/agents/agente_01_circle.png .. agente_18_circle.png (96x96 dossie)
  - native/romfs/ui/icons/*.png (todos os SVGs em 2x via rsvg-convert + titulos metalicos
    + molduras 2x anti-aliased com mascaras de canto arredondado e degradês exatos do HTML)
"""
import base64
import io
import math
import os
import re
import subprocess
import tempfile
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HTML_PATH = os.path.join(ROOT, "docs", "ui", "jogo_completo.html")
ICONS_DIR = os.path.join(ROOT, "native", "romfs", "ui", "icons")
AGENTS_DIR = os.path.join(ROOT, "native", "romfs", "ui", "agents")
FONT_SAIRA_800 = os.path.join(ROOT, "native", "romfs", "fonts", "SairaCondensed-ExtraBold.ttf")

os.makedirs(ICONS_DIR, exist_ok=True)
os.makedirs(AGENTS_DIR, exist_ok=True)


def rasterize_svg(svg_code: str, out_name: str, w: int, h: int):
    full_svg = f'<?xml version="1.0" encoding="UTF-8"?>\n{svg_code}'
    if 'xmlns=' not in full_svg:
        full_svg = full_svg.replace('<svg ', '<svg xmlns="http://www.w3.org/2000/svg" ', 1)
    out_path = os.path.join(ICONS_DIR, out_name)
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


def extract_18_agents():
    with open(HTML_PATH, "r", encoding="utf-8") as f:
        html = f.read()
    imgs = re.findall(r'data:image/(png|jpeg|webp);base64,([A-Za-z0-9+/=]+)', html)
    assert len(imgs) == 18, f"Expected 18 agent images, got {len(imgs)}"
    for i, (fmt, b64) in enumerate(imgs, 1):
        raw = base64.b64decode(b64)
        # 1. Save exact 500x500 JPEG
        jpg_path = os.path.join(AGENTS_DIR, f"agente_{i:02d}.jpg")
        with open(jpg_path, "wb") as out:
            out.write(raw)
        # 2. Create crisp 96x96 circular avatar with 3px #54657A border for Dossie
        im = Image.open(io.BytesIO(raw)).convert("RGBA")
        S = 192
        im_r = im.resize((S, S), Image.Resampling.LANCZOS)
        circ = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        mask = Image.new("L", (S, S), 0)
        ImageDraw.Draw(mask).ellipse((4, 4, S - 5, S - 5), fill=255)
        circ.paste(im_r, (0, 0), mask)
        ImageDraw.Draw(circ).ellipse((3, 3, S - 4, S - 4), outline=(84, 101, 122, 255), width=6)
        circ.resize((96, 96), Image.Resampling.LANCZOS).save(
            os.path.join(AGENTS_DIR, f"agente_{i:02d}_circle.png"), "PNG", optimize=True
        )
    print("Extracted 18 agents (500x500 JPG + 96x96 circle PNG) to", AGENTS_DIR)


def dots_svg(active_positions, fill="#F0F6FC", stroke_off="#8A94A6"):
    coords = {"u": (32, 13), "d": (32, 51), "l": (13, 32), "r": (51, 32)}
    parts = []
    for k in ("u", "d", "l", "r"):
        cx, cy = coords[k]
        if k in active_positions:
            parts.append(f'<circle cx="{cx}" cy="{cy}" r="11" fill="{fill}" stroke="{fill}" stroke-width="2"/>')
        else:
            parts.append(f'<circle cx="{cx}" cy="{cy}" r="8" fill="none" stroke="{stroke_off}" stroke-width="3"/>')
    return '<svg viewBox="0 0 64 64">' + "".join(parts) + '</svg>'


def generate_all_svgs():
    svgs = [
        # Position dots — Part 1 (white active)
        ("dots_r.png", 124, 124, dots_svg(["r"], "#F0F6FC", "#8A94A6")),
        ("dots_d.png", 124, 124, dots_svg(["d"], "#F0F6FC", "#8A94A6")),
        ("dots_l.png", 124, 124, dots_svg(["l"], "#F0F6FC", "#8A94A6")),
        ("dots_u.png", 124, 124, dots_svg(["u"], "#F0F6FC", "#8A94A6")),
        ("dots_ud.png", 124, 124, dots_svg(["u", "d"], "#F0F6FC", "#8A94A6")),
        # Position dots — Part 2 (gold active #F6D588)
        ("dots_r_gold.png", 124, 124, dots_svg(["r"], "#F6D588", "#8A94A6")),
        ("dots_d_gold.png", 124, 124, dots_svg(["d"], "#F6D588", "#8A94A6")),
        ("dots_l_gold.png", 124, 124, dots_svg(["l"], "#F6D588", "#8A94A6")),
        ("dots_u_gold.png", 124, 124, dots_svg(["u"], "#F6D588", "#8A94A6")),
        ("dots_ud_gold.png", 124, 124, dots_svg(["u", "d"], "#F6D588", "#8A94A6")),
        # Position dots — Vote/Mission halves (white active, bright translucent off)
        ("dots_l_wh.png", 124, 124, dots_svg(["l"], "#FFFFFF", "rgba(255,255,255,0.75)")),
        ("dots_r_wh.png", 124, 124, dots_svg(["r"], "#FFFFFF", "rgba(255,255,255,0.75)")),
        # Stick, up/down arrows, L/R, +/-
        ("footer_stick.png", 124, 124,
         '<svg viewBox="0 0 64 64"><circle cx="32" cy="32" r="27" fill="none" stroke="#8A94A6" stroke-width="3"/><circle cx="32" cy="32" r="19" fill="#16263A" stroke="#F0F6FC" stroke-width="3"/><circle cx="32" cy="32" r="10" fill="none" stroke="#F0F6FC" stroke-width="3"/><path d="M32 5l-5 7h10zM32 59l-5-7h10zM5 32l7-5v10zM59 32l-7-5v10z" fill="#E8B33C"/></svg>'),
        ("footer_ud.png", 124, 124,
         '<svg viewBox="0 0 64 64"><path d="M32 8l14 16H18zM32 56L18 40h28z" fill="#F6D588"/></svg>'),
        ("btn_l.png", 192, 128,
         '<svg viewBox="0 0 96 64"><path d="M18 46 V30 Q18 14 38 14 H72 Q84 14 84 28 V40 Q84 50 74 50 H28 Q18 50 18 46 Z" fill="#1B2A3F" stroke="#F0F6FC" stroke-width="3.5"/><path d="M24 24 Q26 19 36 19 H70" fill="none" stroke="#F6D588" stroke-width="4" stroke-linecap="round"/><text x="48" y="45" text-anchor="middle" font-family="Saira Condensed,sans-serif" font-size="27" font-weight="800" fill="#F6D588">L</text></svg>'),
        ("btn_r.png", 192, 128,
         '<svg viewBox="0 0 96 64"><path d="M78 46 V30 Q78 14 58 14 H24 Q12 14 12 28 V40 Q12 50 22 50 H68 Q78 50 78 46 Z" fill="#1B2A3F" stroke="#F0F6FC" stroke-width="3.5"/><path d="M72 24 Q70 19 60 19 H26" fill="none" stroke="#F6D588" stroke-width="4" stroke-linecap="round"/><text x="48" y="45" text-anchor="middle" font-family="Saira Condensed,sans-serif" font-size="27" font-weight="800" fill="#F6D588">R</text></svg>'),
        ("btn_plus.png", 124, 124,
         '<svg viewBox="0 0 64 64"><circle cx="32" cy="32" r="27" fill="#16263A" stroke="#F0F6FC" stroke-width="3"/><path d="M20 32h24M32 20v24" stroke="#F6D588" stroke-width="6" stroke-linecap="round"/></svg>'),
        ("btn_minus.png", 124, 124,
         '<svg viewBox="0 0 64 64"><circle cx="32" cy="32" r="27" fill="#16263A" stroke="#F0F6FC" stroke-width="3"/><path d="M20 32h24" stroke="#F6D588" stroke-width="6" stroke-linecap="round"/></svg>'),

        # Mode emblems (Onde jogar)
        ("ico_tv_gold.png", 660, 496,
         '<svg viewBox="0 0 320 240" fill="none" stroke="#E8B33C" stroke-width="9" stroke-linecap="round" stroke-linejoin="round"><rect x="34" y="34" width="252" height="150" rx="20"/><path d="M138 82l58 27-58 27z"/><path d="M160 184v22M104 214h112"/></svg>'),
        ("ico_board_gold.png", 660, 496,
         '<svg viewBox="0 0 320 240" fill="none" stroke="#9B8D72" stroke-width="9" stroke-linecap="round" stroke-linejoin="round"><ellipse cx="160" cy="120" rx="104" ry="72"/><ellipse cx="160" cy="120" rx="76" ry="48"/><rect x="132" y="92" width="24" height="36" rx="6" transform="rotate(-10 144 110)"/><rect x="164" y="92" width="24" height="36" rx="6" transform="rotate(10 176 110)"/><circle cx="160" cy="120" r="6" fill="#9B8D72" stroke="none"/><circle cx="160" cy="30" r="11" fill="#9B8D72" stroke="none"/><circle cx="160" cy="210" r="11" fill="#9B8D72" stroke="none"/><circle cx="38" cy="120" r="11" fill="#9B8D72" stroke="none"/><circle cx="282" cy="120" r="11" fill="#9B8D72" stroke="none"/></svg>'),

        # Team & Scoreboard icons
        ("ico_res_blue.png", 240, 240,
         '<svg viewBox="0 0 120 120" fill="none" stroke="#2E9BFF" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"><path d="M60 12l38 14v30c0 26-16 42-38 52C38 98 22 82 22 56V26z"/><path d="M60 34v48M40 52h40"/></svg>'),
        ("ico_spy_red.png", 240, 240,
         '<svg viewBox="0 0 120 120" fill="none" stroke="#FF2E31" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"><path d="M28 14l42 42M92 14L50 56"/><path d="M70 56l20 20M50 56L30 76"/><circle cx="95" cy="81" r="6"/><circle cx="25" cy="81" r="6"/></svg>'),
        ("ico_score_shield.png", 236, 236,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#5EA8E0" stroke-width="1.8"><path d="M12 3l7 3v5c0 5-3 8-7 10-4-2-7-5-7-10V6z"/><path d="M12 7v9M8.5 10.5h7"/></svg>'),
        ("ico_score_swords.png", 236, 236,
         '<svg viewBox="0 0 64 64" fill="none" stroke="#F08A91" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"><path d="M9 3l29 29-6 6L9 15z" fill="rgba(240,138,145,.28)"/><path d="M55 3L26 32l6 6 23-23z" fill="rgba(240,138,145,.28)"/><path d="M27 41l10-10M37 41L27 31" stroke-width="4.5"/><path d="M38 38l9 9M26 38l-9 9"/><circle cx="50" cy="50" r="4" fill="#F08A91" stroke="none"/><circle cx="14" cy="50" r="4" fill="#F08A91" stroke="none"/></svg>'),

        # Controller diagrams (Central de Controles)
        ("ctrl_one.png", 460, 252,
         '<svg viewBox="0 0 230 126"><rect x="6" y="10" width="218" height="106" rx="53" fill="#0B1420" stroke="#8A94A6" stroke-width="5"/><circle cx="62" cy="63" r="26" fill="#16263A" stroke="#E8B33C" stroke-width="5"/><circle cx="168" cy="34" r="10" fill="none" stroke="#8A94A6" stroke-width="4"/><circle cx="168" cy="92" r="10" fill="none" stroke="#8A94A6" stroke-width="4"/><circle cx="139" cy="63" r="10" fill="none" stroke="#8A94A6" stroke-width="4"/><circle cx="197" cy="63" r="14" fill="#F0F6FC"/></svg>'),
        ("ctrl_joycon.png", 420, 184,
         '<svg viewBox="0 0 210 92"><rect x="5" y="8" width="200" height="76" rx="38" fill="#0B1420" stroke="#8A94A6" stroke-width="5"/><rect x="58" y="2" width="94" height="14" rx="7" fill="#E8B33C"/><circle cx="48" cy="46" r="19" fill="#16263A" stroke="#E8B33C" stroke-width="5"/><circle cx="152" cy="26" r="8" fill="none" stroke="#8A94A6" stroke-width="4"/><circle cx="152" cy="66" r="8" fill="none" stroke="#8A94A6" stroke-width="4"/><circle cx="129" cy="46" r="8" fill="none" stroke="#8A94A6" stroke-width="4"/><circle cx="175" cy="46" r="11" fill="#F0F6FC"/></svg>'),
        ("ico_person_gold.png", 92, 132,
         '<svg viewBox="0 0 46 66"><defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#F6D588"/><stop offset="100%" stop-color="#8A6920"/></linearGradient></defs><circle cx="23" cy="19" r="15" fill="url(#g)" stroke="#F6D588" stroke-width="2.5"/><path d="M6 62 C6 42 40 42 40 62 Z" fill="url(#g)" stroke="#F6D588" stroke-width="2.5"/></svg>'),
        ("ico_person_blue.png", 92, 132,
         '<svg viewBox="0 0 46 66"><defs><linearGradient id="b" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#5DB9FF"/><stop offset="100%" stop-color="#1A5082"/></linearGradient></defs><circle cx="23" cy="19" r="15" fill="url(#b)" stroke="#7FC4FF" stroke-width="2.5"/><path d="M6 62 C6 42 40 42 40 62 Z" fill="url(#b)" stroke="#7FC4FF" stroke-width="2.5"/></svg>'),

        # Rules 5-step icons (clean gold/themed line icons matching Chrome ref)
        ("rule_step_1.png", 320, 320,
         '<svg viewBox="0 0 120 120" fill="none" stroke="#E8B33C" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"><path d="M22 34c12-8 26-8 38 2 12-10 26-10 38-2v52c-12-8-26-8-38 2-12-10-26-10-38-2z"/><circle cx="44" cy="56" r="5" fill="#E8B33C"/><circle cx="76" cy="56" r="5" fill="#E8B33C"/></svg>'),
        ("rule_step_2.png", 320, 320,
         '<svg viewBox="0 0 120 120" fill="none" stroke="#E8B33C" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"><path d="M18 84l-6-44 30 24 18-34 18 34 30-24-6 44z"/><path d="M20 98h80"/></svg>'),
        ("rule_step_3.png", 320, 320,
         '<svg viewBox="0 0 120 120" fill="none" stroke="#E8B33C" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"><path d="M28 52h64l-6 50H34z"/><path d="M42 52V30l18-12 18 12v22"/><path d="M48 74l9 9 16-18"/></svg>'),
        ("rule_step_4.png", 320, 320,
         '<svg viewBox="0 0 200 200" fill="none" stroke="#E8B33C" stroke-width="9" stroke-linecap="round" stroke-linejoin="round"><rect x="22" y="48" width="156" height="106" rx="18"/><path d="M26 58 L100 116 L174 58"/><circle cx="100" cy="126" r="22" fill="#E8B33C" stroke="none"/><path d="M100 114 V128 M100 137 h.1" stroke="#111926" stroke-width="8"/></svg>'),
        ("rule_step_5.png", 320, 320,
         '<svg viewBox="0 0 200 200" fill="none" stroke="#E8B33C" stroke-width="9" stroke-linecap="round" stroke-linejoin="round"><path d="M58 34 H142 V86 Q142 128 100 128 Q58 128 58 86 Z"/><path d="M58 48 H30 Q30 92 66 98 M142 48 H170 Q170 92 134 98"/><path d="M100 128 V152 M66 172 H134 M84 152 H116 L122 172 H78 Z"/></svg>'),

        # Update big icon
        ("ico_update_big.png", 240, 240,
         '<svg viewBox="0 0 120 120" fill="none" stroke-linecap="round" stroke-linejoin="round"><circle cx="60" cy="60" r="47" fill="rgba(232,179,60,.08)" stroke="#E8B33C" stroke-width="6"/><path d="M60 32v34" stroke="#F6D588" stroke-width="8"/><path d="M43 52l17 17 17-17" stroke="#F6D588" stroke-width="8"/><path d="M38 84h44" stroke="#E8B33C" stroke-width="7"/></svg>'),

        # Part 2 icons
        ("ico_bot.png", 72, 72,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#CFD8E3" stroke-width="1.9"><rect x="5" y="9" width="14" height="10" rx="3"/><path d="M12 9V5M9 5h6"/><circle cx="9.5" cy="14" r="1.3" fill="#CFD8E3"/><circle cx="14.5" cy="14" r="1.3" fill="#CFD8E3"/></svg>'),
        ("ico_bot_gold.png", 72, 72,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#E8B33C" stroke-width="2.1"><rect x="5" y="9" width="14" height="10" rx="3" fill="rgba(232,179,60,.22)"/><path d="M12 9V5M9 5h6"/><circle cx="9.5" cy="14" r="1.3" fill="#F6D588"/><circle cx="14.5" cy="14" r="1.3" fill="#F6D588"/></svg>'),
        ("ico_eye_closed.png", 300, 300,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#F6D588" stroke-width="1.5" stroke-linecap="round"><path d="M3 5l18 14"/><path d="M10 5.2A9 9 0 0 1 21 12a13 13 0 0 1-3 3.5M6 7A12.6 12.6 0 0 0 3 12a13 13 0 0 0 9 5.5c1.6 0 3-.4 4.3-1"/></svg>'),
        ("ico_chev_up.png", 96, 56,
         '<svg viewBox="0 0 48 28"><path d="M6 22L24 7l18 15" fill="none" stroke="#F6D588" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/></svg>'),
        ("ico_chev_dn.png", 96, 56,
         '<svg viewBox="0 0 48 28"><path d="M6 6l18 15L42 6" fill="none" stroke="#F6D588" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/></svg>'),
        ("ico_half_yes.png", 336, 336,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#2FBF71" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3l7 3v5c0 5-3 8-7 10-4-2-7-5-7-10V6z" fill="rgba(47,191,113,.16)"/><path d="M8.6 12.2l2.4 2.4 4.6-5" stroke-width="2.2"/></svg>'),
        ("ico_half_no.png", 336, 336,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#FF5A5E" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3l7 3v5c0 5-3 8-7 10-4-2-7-5-7-10V6z" fill="rgba(255,46,49,.16)"/><path d="M9.2 9.2l5.6 5.6M14.8 9.2l-5.6 5.6" stroke-width="2.2"/></svg>'),
        ("ico_half_ok.png", 336, 336,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#5EA8E0" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3l7 3v5c0 5-3 8-7 10-4-2-7-5-7-10V6z" fill="rgba(46,155,255,.18)"/><path d="M8.6 12.2l2.4 2.4 4.6-5" stroke-width="2.1"/></svg>'),
        ("ico_half_bomb.png", 336, 336,
         '<svg viewBox="0 0 24 24" fill="none" stroke="#FF5A5E" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><circle cx="10.5" cy="14.5" r="6.5" fill="rgba(255,46,49,.18)"/><path d="M14.8 9.6l1.7-1.9M17.8 4.6l.9 1.8M20.4 6.4l-1.9.6M19.6 3.4l-.4 2"/><path d="M8 12.2a3.4 3.4 0 0 1 2-2" stroke-width="2"/></svg>'),

        # Leader crown badge (64x64 gold circle + dark crown)
        ("ico_crown_badge.png", 128, 128,
         '<svg viewBox="0 0 64 64"><defs><linearGradient id="cg" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#F6D588"/><stop offset="100%" stop-color="#E8B33C"/></linearGradient></defs><circle cx="32" cy="32" r="30" fill="url(#cg)"/><path d="M15 43h34l-3.4-16-8.5 7L32 22l-5.1 12-8.5-7z" fill="#241A02"/></svg>'),
        # Next leader flag badge (56x56 dark circle + blue ring + flag)
        ("ico_next_badge.png", 112, 112,
         '<svg viewBox="0 0 56 56"><circle cx="28" cy="28" r="25" fill="rgba(5,9,16,.78)" stroke="#2D9AFF" stroke-width="3"/><g transform="translate(12,12) scale(1.33)" fill="none" stroke="#2D9AFF" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M6 21V4"/><path d="M6 5h11l-3 4 3 4H6" fill="rgba(45,154,255,.35)"/></g></svg>'),
        # Picked checkmark badge (58x58 gold circle + dark check)
        ("ico_picked_check.png", 116, 116,
         '<svg viewBox="0 0 58 58"><circle cx="29" cy="29" r="27" fill="#E8B33C"/><path d="M17 30l8 8 16-17" fill="none" stroke="#241A02" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/></svg>'),
        # Chosen checkmark badge (48x48 green circle + dark check)
        ("ico_chosen_check.png", 96, 96,
         '<svg viewBox="0 0 48 48"><circle cx="24" cy="24" r="22" fill="#2FBF71"/><path d="M14 25l7 7 13-14" fill="none" stroke="#04240F" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/></svg>'),
        # Pause circle badge (170x170 glowing gold ring + 2 bars)
        ("ico_pause_badge.png", 340, 340,
         '<svg viewBox="0 0 170 170"><circle cx="85" cy="85" r="78" fill="rgba(232,179,60,.12)" stroke="#E8B33C" stroke-width="6"/><rect x="52" y="42" width="26" height="86" rx="10" fill="#F6D588"/><rect x="92" y="42" width="26" height="86" rx="10" fill="#F6D588"/></svg>'),
        # Small icons for history/cards
        ("dot_m_empty.png", 56, 56,
         '<svg viewBox="0 0 28 28"><circle cx="14" cy="14" r="11" fill="none" stroke="#7D8EA3" stroke-width="2.8" stroke-dasharray="4 3"/></svg>'),
        ("dot_m_now.png", 56, 56,
         '<svg viewBox="0 0 28 28"><circle cx="14" cy="14" r="11" fill="rgba(246,213,136,.35)" stroke="#F6D588" stroke-width="3"/></svg>'),
        ("dot_m_win.png", 56, 56,
         '<svg viewBox="0 0 28 28"><circle cx="14" cy="14" r="12" fill="#2E9BFF"/><path d="M8.5 14.5l3.6 3.6 7.4-7.8" fill="none" stroke="#FFFFFF" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/></svg>'),
        ("dot_m_lose.png", 56, 56,
         '<svg viewBox="0 0 28 28"><circle cx="14" cy="14" r="12" fill="#FF2E31"/><path d="M9.5 9.5l9 9M18.5 9.5l-9 9" fill="none" stroke="#FFFFFF" stroke-width="3" stroke-linecap="round"/></svg>'),
        ("dot_v_empty.png", 56, 56,
         '<svg viewBox="0 0 28 28"><circle cx="14" cy="14" r="11" fill="none" stroke="#55677C" stroke-width="3"/></svg>'),
        ("dot_v_yes.png", 56, 56,
         '<svg viewBox="0 0 28 28"><circle cx="14" cy="14" r="12" fill="#2FBF71"/><path d="M8.5 14.5l3.6 3.6 7.4-7.8" fill="none" stroke="#FFFFFF" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/></svg>'),
        ("dot_v_no.png", 56, 56,
         '<svg viewBox="0 0 28 28"><circle cx="14" cy="14" r="12" fill="#FF2E31"/><path d="M9.5 9.5l9 9M18.5 9.5l-9 9" fill="none" stroke="#FFFFFF" stroke-width="3" stroke-linecap="round"/></svg>'),
        # Reject track dots (32x32)
        ("rej_empty.png", 64, 64,
         '<svg viewBox="0 0 32 32"><circle cx="16" cy="16" r="13" fill="none" stroke="#64768C" stroke-width="3"/></svg>'),
        ("rej_filled.png", 64, 64,
         '<svg viewBox="0 0 32 32"><circle cx="16" cy="16" r="13.5" fill="#C05A63" stroke="#E79AA0" stroke-width="3"/><path d="M11 11l10 10M21 11l-10 10" fill="none" stroke="#FFFFFF" stroke-width="3.2" stroke-linecap="round"/></svg>'),
    ]
    for name, w, h, code in svgs:
        rasterize_svg(code, name, w, h)
    print(f"Rasterized {len(svgs)} SVGs to {ICONS_DIR}")


def make_gradient_title(text, filename, font_px=64, spacing=7, gold=False, height_px=110):
    S = 2
    font = ImageFont.truetype(FONT_SAIRA_800, font_px * S)
    sp = spacing * S
    tmp = ImageDraw.Draw(Image.new("RGBA", (10, 10)))
    widths = [tmp.textlength(ch, font=font) for ch in text]
    total_w = int(math.ceil(sum(widths) + sp * max(0, len(text) - 1)))
    pad_x = 22 * S
    W = total_w + 2 * pad_x
    H = height_px * S

    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    cx = float(pad_x)
    y_draw = int((H - font_px * S * 1.12) * 0.42)
    for ch, cw in zip(text, widths):
        md.text((cx, y_draw), ch, font=font, fill=255)
        cx += cw + sp

    bbox = mask.getbbox()
    if not bbox:
        return (W // S, H // S)
    y0, y1 = bbox[1], bbox[3]
    span = max(1, y1 - y0)

    grad = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gp = grad.load()
    for y in range(y0, min(H, y1)):
        t = (y - y0) / float(span)
        if gold:
            if t <= 0.28:
                col = (255, 255, 255)
            elif t <= 0.58:
                u = (t - 0.28) / 0.30
                col = (int(255 + (246 - 255) * u), int(255 + (213 - 255) * u), int(255 + (136 - 255) * u))
            else:
                u = (t - 0.58) / 0.42
                col = (int(246 + (185 - 246) * u), int(213 + (138 - 213) * u), int(136 + (46 - 136) * u))
        else:
            if t <= 0.30:
                col = (255, 255, 255)
            elif t <= 0.62:
                u = (t - 0.30) / 0.32
                col = (int(255 + (185 - 255) * u), int(255 + (196 - 255) * u), int(255 + (212 - 255) * u))
            else:
                u = (t - 0.62) / 0.38
                col = (int(185 + (136 - 185) * u), int(196 + (136 - 196) * u), int(212 + (136 - 212) * u))
        for x in range(W):
            gp[x, y] = col + (255,)

    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sh = Image.new("RGBA", (W, H), (2, 5, 10, 217))
    out.paste(sh, (0, (5 if gold else 3) * S), mask)
    out.paste(grad, (0, 0), mask)
    out = out.resize((W // S, H // S), Image.Resampling.LANCZOS)
    out.save(os.path.join(ICONS_DIR, filename), "PNG", optimize=True)
    return out.size


def generate_all_titles():
    titles = [
        ("NOVA PARTIDA", "title_nova_partida.png", 64, 7, False, 106),
        ("QUANTOS JOGADORES?", "title_quantos_jogadores.png", 64, 7, False, 106),
        ("CENTRAL DE CONTROLES", "title_central_de_controles.png", 64, 7, False, 106),
        ("TESTAR CONTROLES", "title_testar_controles.png", 64, 7, False, 106),
        ("REGRAS DA PARTIDA", "title_regras_da_partida.png", 64, 7, False, 106),
        ("CONTINUAR", "title_continuar.png", 64, 7, False, 106),
        ("REGRAS", "title_regras.png", 64, 7, False, 106),
        ("AJUSTES", "title_ajustes.png", 64, 7, False, 106),
        ("ATUALIZAR", "title_atualizar.png", 64, 7, False, 106),
        ("QUEM VAI JOGAR?", "title_quem_vai_jogar.png", 64, 7, False, 106),
        ("HISTÓRICO DA PARTIDA", "title_historico_da_partida.png", 64, 7, False, 106),
        ("PAUSA", "title_pausa.png", 128, 6, False, 170),
        ("VAI COMEÇAR O JOGO", "title_vai_comecar.png", 156, 3, True, 210),
        ("HORA DE DEBATER", "title_hora_de_debater.png", 156, 3, True, 210),
    ]
    sizes = {}
    for txt, fn, px, sp, g, h in titles:
        sizes[fn] = make_gradient_title(txt, fn, px, sp, g, h)
    for k, v in sizes.items():
        print(f"  {k}: {v}")


def make_photo_card_overlay(w, h, r, border_w, border_rgb, filename,
                            top_tint_rgba=None, shade_start=0.46, mask_bg=(11, 18, 29)):
    """Overlay PNG 2x sobre foto quadrada em RmlUi:
    1) Mascara externa com cor do palco (#0B121D) recortando cantos arredondados perfeitos;
    2) Degrade escuro inferior (ou tingimento dourado/verde/azul/vermelho no topo);
    3) Borda arredondada nitida em 2x."""
    S = 2
    W, H = w * S, h * S
    R = r * S
    BW = border_w * S

    # Inside gradient shade/tint
    inner = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    px = inner.load()
    for y in range(H):
        t = y / float(H - 1)
        rr, gg, bb, aa = 0, 0, 0, 0
        # Top tint (picked gold / done green / approved blue / rejected red)
        if top_tint_rgba and t < 0.55:
            u = 1.0 - (t / 0.55)
            ta = int(round(top_tint_rgba[3] * u))
            rr, gg, bb, aa = top_tint_rgba[0], top_tint_rgba[1], top_tint_rgba[2], ta
        # Bottom dark shade for crisp name readability
        if t >= shade_start:
            if t < 0.72:
                sa = 0.78 * ((t - shade_start) / max(0.01, 0.72 - shade_start))
            elif t < 0.92:
                sa = 0.78 + 0.20 * ((t - 0.72) / 0.20)
            else:
                sa = 0.98
            # Alpha-composite dark (5,9,16,sa) over top tint
            s_a = sa
            d_a = aa / 255.0
            out_a = s_a + d_a * (1.0 - s_a)
            if out_a > 0:
                rr = int(round((5 * s_a + rr * d_a * (1.0 - s_a)) / out_a))
                gg = int(round((9 * s_a + gg * d_a * (1.0 - s_a)) / out_a))
                bb = int(round((16 * s_a + bb * d_a * (1.0 - s_a)) / out_a))
                aa = int(round(out_a * 255))
        if aa > 0:
            row_col = (rr, gg, bb, aa)
            for x in range(W):
                px[x, y] = row_col

    # Rounded mask (white inside rounded rect, black outside)
    rmask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(rmask).rounded_rectangle((0, 0, W - 1, H - 1), radius=R, fill=255)
    inv_mask = Image.eval(rmask, lambda v: 255 - v)

    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    # Paste inner shade inside rounded rect
    out.paste(inner, (0, 0), rmask)
    # Paint outer stage-colored corner mask so square photo corners never poke out
    outer = Image.new("RGBA", (W, H), mask_bg + (255,))
    out.paste(outer, (0, 0), inv_mask)
    # Draw crisp rounded border on top
    ImageDraw.Draw(out).rounded_rectangle((0, 0, W - 1, H - 1), radius=R,
                                          outline=border_rgb + (255,), width=BW)
    out.resize((w, h), Image.Resampling.LANCZOS).save(os.path.join(ICONS_DIR, filename), "PNG", optimize=True)


def make_grad_panel(w, h, r, top_rgba, bot_rgba, border_w, border_rgb, filename,
                    angle_deg=180.0, border_alpha=255):
    S = 2
    W, H = w * S, h * S
    R = r * S
    BW = border_w * S
    rad = math.radians(angle_deg)
    dx, dy = math.sin(rad), -math.cos(rad)
    L = max(1.0, abs(W * dx) + abs(H * dy))

    grad = Image.new("RGBA", (W, H))
    px = grad.load()
    if abs(angle_deg - 180.0) < 0.1 or abs(angle_deg - 0.0) < 0.1:
        for y in range(H):
            t = y / float(max(1, H - 1))
            if abs(angle_deg) < 0.1:
                t = 1.0 - t
            col = tuple(int(round(top_rgba[k] + (bot_rgba[k] - top_rgba[k]) * t)) for k in range(4))
            for x in range(W):
                px[x, y] = col
    else:
        for y in range(H):
            for x in range(W):
                t = max(0.0, min(1.0, ((x - W * 0.5) * dx + (y - H * 0.5) * dy) / L + 0.5))
                px[x, y] = tuple(int(round(top_rgba[k] + (bot_rgba[k] - top_rgba[k]) * t)) for k in range(4))

    mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, W - 1, H - 1), radius=R, fill=255)
    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    out.paste(grad, (0, 0), mask)
    if border_w > 0:
        ImageDraw.Draw(out).rounded_rectangle((0, 0, W - 1, H - 1), radius=R,
                                              outline=border_rgb + (border_alpha,), width=BW)
    out.resize((w, h), Image.Resampling.LANCZOS).save(os.path.join(ICONS_DIR, filename), "PNG", optimize=True)


def generate_ui_panels_and_cards():
    # 1. Photo card overlays (4:3 7-10p cards + tall 5-6p cards + mini vote/mission cards + role + leader + agent)
    make_photo_card_overlay(416, 340, 34, 4, (60, 76, 97), "card_ov_neutral.png")
    make_photo_card_overlay(416, 340, 34, 6, (246, 213, 136), "card_ov_cursor.png")
    make_photo_card_overlay(416, 340, 34, 4, (232, 179, 60), "card_ov_picked.png",
                            top_tint_rgba=(232, 179, 60, 92))
    make_photo_card_overlay(416, 340, 34, 6, (246, 213, 136), "card_ov_picked_cursor.png",
                            top_tint_rgba=(232, 179, 60, 92))

    make_photo_card_overlay(330, 580, 34, 4, (60, 76, 97), "card_ov_tall_neutral.png")
    make_photo_card_overlay(330, 580, 34, 6, (246, 213, 136), "card_ov_tall_cursor.png")
    make_photo_card_overlay(330, 580, 34, 4, (232, 179, 60), "card_ov_tall_picked.png",
                            top_tint_rgba=(232, 179, 60, 92))
    make_photo_card_overlay(330, 580, 34, 6, (246, 213, 136), "card_ov_tall_picked_cursor.png",
                            top_tint_rgba=(232, 179, 60, 92))

    # Mini cards (votacao / missao / resultado)
    make_photo_card_overlay(205, 242, 26, 4, (60, 76, 97), "mini_ov_wait.png", shade_start=0.55)
    make_photo_card_overlay(205, 242, 26, 6, (246, 213, 136), "mini_ov_turn.png", shade_start=0.55)
    make_photo_card_overlay(205, 242, 26, 5, (53, 208, 127), "mini_ov_done.png",
                            top_tint_rgba=(53, 208, 127, 92), shade_start=0.55)
    make_photo_card_overlay(205, 242, 26, 5, (46, 155, 255), "mini_ov_voted.png",
                            top_tint_rgba=(46, 155, 255, 92), shade_start=0.55)
    make_photo_card_overlay(205, 242, 26, 5, (255, 46, 49), "mini_ov_rejected.png",
                            top_tint_rgba=(255, 46, 49, 92), shade_start=0.55)

    # Role card (540x580), partner mini (190x224), leader intro (300x360), settings agent (420x420)
    make_photo_card_overlay(540, 580, 44, 6, (94, 168, 224), "role_ov_blue.png", shade_start=0.45)
    make_photo_card_overlay(540, 580, 44, 6, (255, 90, 94), "role_ov_red.png", shade_start=0.45)
    make_photo_card_overlay(190, 224, 28, 4, (255, 46, 49), "partner_ov_red.png", shade_start=0.55)
    make_photo_card_overlay(300, 360, 40, 6, (232, 179, 60), "leader_ov_gold.png", shade_start=0.72)
    make_photo_card_overlay(420, 420, 36, 4, (68, 118, 168), "agent_ov_blue.png", shade_start=0.80)

    # 2. Half-screen Vote / Mission cards (860x440, r=44, 6px border, 170deg)
    make_grad_panel(860, 440, 44, (24, 92, 62, 240), (14, 38, 30, 240), 6, (47, 191, 113), "half_green.png", 170.0)
    make_grad_panel(860, 440, 44, (108, 24, 30, 240), (42, 14, 19, 240), 6, (255, 46, 49), "half_red.png", 170.0)
    make_grad_panel(860, 440, 44, (24, 76, 128, 240), (13, 32, 54, 240), 6, (46, 155, 255), "half_blue.png", 170.0)

    # 3. Reveal cards (300x430, r=36, 6px border)
    # Back: diagonal stripes + gold border + shield
    S = 2
    W, H, R = 300 * S, 430 * S, 36 * S
    bk = Image.new("RGBA", (W, H), (16, 28, 46, 255))
    bd = ImageDraw.Draw(bk)
    for k in range(-H, W + H, 104):
        bd.polygon([(k, 0), (k + 52, 0), (k + 52 - H, H), (k - H, H)], fill=(22, 38, 63, 255))
    rmask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(rmask).rounded_rectangle((0, 0, W - 1, H - 1), radius=R, fill=255)
    bk_r = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    bk_r.paste(bk, (0, 0), rmask)
    ImageDraw.Draw(bk_r).rounded_rectangle((0, 0, W - 1, H - 1), radius=R, outline=(232, 179, 60, 255), width=12)
    sh = Image.open(os.path.join(ICONS_DIR, "ico_score_shield.png")).convert("RGBA").resize((240, 240), Image.Resampling.LANCZOS)
    bk_r.alpha_composite(sh, ((W - 240) // 2, (H - 240) // 2))
    bk_r.resize((300, 430), Image.Resampling.LANCZOS).save(os.path.join(ICONS_DIR, "rcard_back.png"), "PNG", optimize=True)

    make_grad_panel(300, 430, 36, (26, 86, 146, 245), (14, 34, 58, 245), 6, (46, 155, 255), "rcard_win.png", 170.0)
    make_grad_panel(300, 430, 36, (124, 24, 32, 245), (44, 15, 20, 245), 6, (255, 46, 49), "rcard_lose.png", 170.0)

    # 4. Scoreboard sides (408x216)
    for fn, left_c, right_c, b_side, b_col, lead in [
        ("score_side_blue.png",      (29, 111, 184, 118), (29, 111, 184, 20), "R", (94, 168, 224, 190), False),
        ("score_side_blue_lead.png", (29, 111, 184, 138), (29, 111, 184, 32), "R", (94, 168, 224, 220), True),
        ("score_side_red.png",       (192, 58, 68, 20),   (192, 58, 68, 112), "L", (224, 106, 114, 190), False),
        ("score_side_red_lead.png",  (192, 58, 68, 32),   (192, 58, 68, 132), "L", (224, 106, 114, 220), True),
    ]:
        W, H = 408, 216
        im = Image.new("RGBA", (W, H), (6, 11, 17, 255))
        px = im.load()
        for x in range(W):
            t = x / float(W - 1)
            r = int(round(left_c[0] + (right_c[0] - left_c[0]) * t))
            g = int(round(left_c[1] + (right_c[1] - left_c[1]) * t))
            b = int(round(left_c[2] + (right_c[2] - left_c[2]) * t))
            a = (left_c[3] + (right_c[3] - left_c[3]) * t) / 255.0
            cr = int(round(6 * (1 - a) + r * a))
            cg = int(round(11 * (1 - a) + g * a))
            cb = int(round(17 * (1 - a) + b * a))
            for y in range(H):
                px[x, y] = (cr, cg, cb, 255)
        d = ImageDraw.Draw(im)
        if b_side == "R":
            d.rectangle((W - 3, 0, W - 1, H - 1), fill=b_col)
        else:
            d.rectangle((0, 0, 2, H - 1), fill=b_col)
        if lead:
            d.rectangle((0, 0, W - 1, 2), fill=(246, 213, 136, 95))
            d.rectangle((0, H - 3, W - 1, H - 1), fill=(246, 213, 136, 95))
        im.save(os.path.join(ICONS_DIR, fn), "PNG", optimize=True)

    # 5. Scoreboard R1..R5 balls (104x104 -> 2x)
    for fn, fill_t, fill_b, b_col, glow in [
        ("ball_empty.png", (18, 25, 36, 255),  (14, 20, 30, 255),  (84, 101, 122), False),
        ("ball_now.png",   (24, 30, 40, 255),  (16, 22, 32, 255),  (246, 213, 136), True),
        ("ball_win.png",   (46, 134, 200, 255),(29, 95, 150, 255), (121, 189, 235), False),
        ("ball_lose.png",  (198, 90, 100, 255),(147, 64, 75, 255), (231, 154, 160), False),
    ]:
        S = 208
        im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        grad = Image.new("RGBA", (S, S))
        gpx = grad.load()
        for y in range(S):
            t = y / float(S - 1)
            c = tuple(int(round(fill_t[k] + (fill_b[k] - fill_t[k]) * t)) for k in range(4))
            for x in range(S):
                gpx[x, y] = c
        m = Image.new("L", (S, S), 0)
        ImageDraw.Draw(m).ellipse((12, 12, S - 13, S - 13), fill=255)
        if glow:
            gl = Image.new("RGBA", (S, S), (0, 0, 0, 0))
            ImageDraw.Draw(gl).ellipse((12, 12, S - 13, S - 13), fill=(246, 213, 136, 135))
            gl = gl.filter(ImageFilter.GaussianBlur(radius=12))
            im = Image.alpha_composite(im, gl)
        im.paste(grad, (0, 0), m)
        ImageDraw.Draw(im).ellipse((12, 12, S - 13, S - 13), outline=b_col + (255,), width=10)
        im.resize((104, 104), Image.Resampling.LANCZOS).save(os.path.join(ICONS_DIR, fn), "PNG", optimize=True)

    # 6. Reusable Part 1 / Part 2 rounded buttons & panels (zero CSS seam!)
    make_grad_panel(460, 96, 26, (246, 213, 136, 255), (232, 179, 60, 255), 0, (246, 213, 136), "btn_gold_rect.png")
    make_grad_panel(460, 96, 26, (246, 213, 136, 255), (232, 179, 60, 255), 4, (255, 255, 255), "btn_gold_rect_sel.png")
    make_grad_panel(460, 96, 26, (46, 155, 255, 255), (22, 99, 184, 255), 0, (46, 155, 255), "btn_blue_rect.png")
    make_grad_panel(460, 96, 26, (58, 70, 88, 255), (27, 42, 63, 255), 0, (115, 115, 115), "btn_dark_rect.png")
    make_grad_panel(460, 96, 26, (58, 70, 88, 255), (27, 42, 63, 255), 4, (246, 213, 136), "btn_dark_rect_sel.png")

    # Pills (primary gold CTA, dark pill, blue active tab, dark tab)
    make_grad_panel(360, 76, 38, (232, 179, 60, 255), (232, 179, 60, 255), 0, (232, 179, 60), "pill_gold.png")
    make_grad_panel(360, 76, 38, (246, 213, 136, 255), (232, 179, 60, 255), 4, (255, 255, 255), "pill_gold_sel.png")
    make_grad_panel(360, 76, 38, (18, 28, 43, 255), (14, 22, 34, 255), 3, (68, 82, 102), "pill_dark.png")
    make_grad_panel(360, 76, 38, (26, 40, 62, 255), (18, 30, 48, 255), 4, (246, 213, 136), "pill_dark_sel.png")
    make_grad_panel(280, 72, 36, (46, 155, 255, 255), (38, 138, 232, 255), 3, (159, 212, 255), "pill_blue_sel.png")
    make_grad_panel(280, 72, 36, (12, 42, 72, 180), (10, 32, 56, 180), 3, (93, 185, 255), "pill_blue_off.png", border_alpha=125)

    # Team boxes (Quantos jogadores & Regras bottom)
    make_grad_panel(540, 270, 34, (13, 48, 84, 240), (10, 28, 50, 240), 4, (46, 155, 255), "panel_team_blue.png")
    make_grad_panel(540, 270, 34, (64, 16, 22, 240), (36, 12, 16, 240), 4, (255, 46, 49), "panel_team_red.png")

    # Generic dark cards for Part 1 (neutral, chosen, focused)
    make_grad_panel(827, 560, 44, (19, 30, 46, 245), (11, 18, 29, 245), 4, (115, 115, 115), "p1_card_big.png")
    make_grad_panel(827, 560, 44, (26, 39, 58, 248), (14, 22, 35, 248), 6, (246, 213, 136), "p1_card_big_sel.png")
    make_grad_panel(542, 460, 38, (19, 30, 46, 245), (11, 18, 29, 245), 4, (115, 115, 115), "p1_card_med.png")
    make_grad_panel(542, 460, 38, (26, 39, 58, 248), (14, 22, 35, 248), 5, (232, 179, 60), "p1_card_med_chosen.png")
    make_grad_panel(542, 460, 38, (30, 44, 66, 250), (15, 24, 38, 250), 6, (246, 213, 136), "p1_card_med_sel.png")
    make_grad_panel(540, 108, 28, (17, 26, 40, 240), (12, 19, 30, 240), 3, (74, 88, 108), "p1_opt.png")
    make_grad_panel(540, 108, 28, (22, 38, 60, 248), (14, 26, 42, 248), 4, (246, 213, 136), "p1_opt_sel.png")
    make_grad_panel(540, 108, 28, (16, 44, 72, 248), (12, 30, 52, 248), 4, (93, 185, 255), "p1_opt_blue.png")
    make_grad_panel(540, 108, 28, (54, 18, 24, 245), (30, 13, 17, 245), 4, (212, 68, 74), "p1_opt_danger.png")
    make_grad_panel(540, 108, 28, (76, 22, 28, 250), (42, 14, 19, 250), 5, (255, 90, 94), "p1_opt_danger_sel.png")

    # Update big gold-tinted banner (1680x360)
    make_grad_panel(1680, 360, 40, (54, 42, 20, 245), (14, 22, 36, 245), 4, (232, 179, 60), "p1_update_hero.png", 120.0, 180)

    # Toggle switches (84x46, r=23)
    for fn, on in [("toggle_on.png", True), ("toggle_off.png", False)]:
        S = 2
        W, H = 84 * S, 46 * S
        im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        bg = (28, 86, 62, 255) if on else (30, 40, 56, 255)
        br = (47, 191, 113, 255) if on else (84, 100, 122, 255)
        d.rounded_rectangle((0, 0, W - 1, H - 1), radius=H // 2, fill=bg, outline=br, width=4)
        kx = (W - H + 8) if on else 8
        knob = (47, 191, 113, 255) if on else (138, 152, 172, 255)
        d.ellipse((kx, 8, kx + H - 17, H - 9), fill=knob)
        im.resize((84, 46), Image.Resampling.LANCZOS).save(os.path.join(ICONS_DIR, fn), "PNG", optimize=True)

    # Ambient radial mood glows (half-res 960x540 — tiny PNGs, smooth bilinear scaling!)
    for fn, rgb, alpha in [
        ("glow_mood_gold.png",  (232, 179, 60), 0.22),
        ("glow_mood_blue.png",  (46, 155, 255), 0.36),
        ("glow_mood_red.png",   (255, 46, 49),  0.36),
        ("glow_mood_green.png", (53, 208, 127), 0.34),
    ]:
        W, H = 640, 360
        im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        px = im.load()
        cx, cy = W * 0.5, H * 0.42
        rx, ry = W * 0.52, H * 0.58
        for y in range(H):
            dy = (y - cy) / ry
            dy2 = dy * dy
            for x in range(W):
                dx = (x - cx) / rx
                d = math.sqrt(dx * dx + dy2)
                if d < 1.0:
                    a = alpha * ((1.0 - d) ** 1.5)
                    px[x, y] = rgb + (int(round(a * 255)),)
        im.save(os.path.join(ICONS_DIR, fn), "PNG", optimize=True)

    # Dossier right gold tab (62x372, rounded left only, rotated text baked in!)
    S = 2
    TW, TH = 62 * S, 372 * S
    tab = Image.new("RGBA", (TW, TH), (0, 0, 0, 0))
    grad = Image.new("RGBA", (TW, TH))
    gpx = grad.load()
    for y in range(TH):
        t = y / float(TH - 1)
        c = (int(246 + (232 - 246) * t), int(213 + (179 - 213) * t), int(136 + (60 - 136) * t), 255)
        for x in range(TW):
            gpx[x, y] = c
    tm = Image.new("L", (TW, TH), 0)
    ImageDraw.Draw(tm).rounded_rectangle((0, 0, TW + 48, TH - 1), radius=48, fill=255)
    tab.paste(grad, (0, 0), tm)
    # Render vertical label "HISTÓRICO DA PARTIDA" rotated 90 deg CW
    fnt = ImageFont.truetype(FONT_SAIRA_800, 26 * S)
    lbl = "HISTÓRICO DA PARTIDA"
    td = ImageDraw.Draw(Image.new("RGBA", (10, 10)))
    sp = 3 * S
    wds = [td.textlength(ch, font=fnt) for ch in lbl]
    lw = int(math.ceil(sum(wds) + sp * (len(lbl) - 1)))
    lh = 44 * S
    txt_im = Image.new("RGBA", (lw + 20, lh), (0, 0, 0, 0))
    txd = ImageDraw.Draw(txt_im)
    cx = 10.0
    for ch, cw in zip(lbl, wds):
        txd.text((cx, 4), ch, font=fnt, fill=(36, 26, 2, 255))
        cx += cw + sp
    rot = txt_im.rotate(-90, expand=True)
    tab.alpha_composite(rot, ((TW - rot.width) // 2, (TH - rot.height) // 2))
    tab.resize((62, 372), Image.Resampling.LANCZOS).save(os.path.join(ICONS_DIR, "dossier_tab.png"), "PNG", optimize=True)

    print("Generated all UI panels, photo card masks, reveal cards, scoreboard sides, balls & glows!")


if __name__ == "__main__":
    extract_18_agents()
    generate_all_svgs()
    generate_all_titles()
    generate_ui_panels_and_cards()
    print("DONE! All v0.19.2 assets generated cleanly.")
