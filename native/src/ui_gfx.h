// ui_gfx.h — Kit gráfico nativo 60fps com ANTI-ALIASING REAL via GPU (SDL2) para Nintendo Switch.
// v0.7.0 — Design System "Sala de Guerra / WAR":
//  - Paleta grafite/aço escovado com alto contraste 3m+ (Azul Operações #1D9BF0,
//    Carmesim Alerta #DC2626, Ouro Comando #EAB308, Ação Principal #22C55E).
//  - Mesa Tática pré-renderizada (coordenadas + holofote central + iluminação dinâmica por fase).
//  - Cantoneiras de mira tática animadas, cartas com bevel metálico, virada 3D (scaleX),
//    relógio HH:MM estilo Switch e rodapé redesenhado com destaque pulsante no botão principal.
#pragma once
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

static const int W = 1280, H = 720;

// ---------- cores e temas selecionáveis (Sala de Guerra / WAR + OLED) ----------
struct Color { Uint8 r, g, b, a = 255; };
static inline Color hex(unsigned v, Uint8 a = 255) {
    return {Uint8(v >> 16), Uint8(v >> 8), Uint8(v), a};
}

static Color C_BG = hex(0x10141A), C_CARD = hex(0x1C232E), C_CARD_TOP = hex(0x252E3C),
    C_CARD_FOCUS = hex(0x263244), C_BORDER = hex(0x374354), C_FOCUS = hex(0xEAB308),
    C_HEADER = hex(0x141922), C_TAB = hex(0x202836), C_PANEL = hex(0x161C25), C_LINE = hex(0x2A3444);
static const Color C_RES = hex(0x1D9BF0), C_RES_DEEP = hex(0x0B2840), C_CMD = hex(0x60A5FA),
    C_SPY = hex(0xDC2626), C_SPY_DEEP = hex(0x3B0D12), C_TEXT = hex(0xF8FAFC),
    C_TEXT2 = hex(0xB8C4D4), C_MUTED = hex(0x7C8A9E), C_GREEN = hex(0x22C55E),
    C_DARK = hex(0x090C10), C_AMBER = hex(0xF59E0B);

static const char* kThemeNames[4] = {
    "Sala de Guerra (WAR)", "OLED Clássico", "Ano Novo Dourado", "Natal Festivo"
};
static const Color C_AVATAR[10] = {
    hex(0x1D9BF0), hex(0xEC4899), hex(0x10B981), hex(0xF59E0B), hex(0x8B5CF6),
    hex(0xEF4444), hex(0x06B6D4), hex(0xF97316), hex(0x6366F1), hex(0x84CC16),
};
static const char* kColorNames[10] = {
    "Azul", "Rosa", "Verde", "Ouro", "Roxo",
    "Vermelho", "Ciano", "Laranja", "Índigo", "Lima"
};

static inline void applyTheme(int idx) {
    if (idx == 1) { // OLED Clássico
        C_BG = hex(0x060911); C_PANEL = hex(0x0C1424); C_HEADER = hex(0x0B1221);
        C_CARD = hex(0x111A2B); C_CARD_TOP = hex(0x18253D); C_CARD_FOCUS = hex(0x192A47);
        C_BORDER = hex(0x25354E); C_LINE = hex(0x1E2D47); C_TAB = hex(0x1A253A); C_FOCUS = hex(0xFACC15);
    } else if (idx == 2) { // Ano Novo Dourado
        C_BG = hex(0x0B0A10); C_PANEL = hex(0x161320); C_HEADER = hex(0x12101B);
        C_CARD = hex(0x1E1A2A); C_CARD_TOP = hex(0x282236); C_CARD_FOCUS = hex(0x31273D);
        C_BORDER = hex(0x5A4528); C_LINE = hex(0x413322); C_TAB = hex(0x251E30); C_FOCUS = hex(0xFDE047);
    } else if (idx == 3) { // Natal Festivo
        C_BG = hex(0x08100B); C_PANEL = hex(0x101F17); C_HEADER = hex(0x0C1811);
        C_CARD = hex(0x162B20); C_CARD_TOP = hex(0x1E3A2C); C_CARD_FOCUS = hex(0x234433);
        C_BORDER = hex(0x34634A); C_LINE = hex(0x274B38); C_TAB = hex(0x1A3326); C_FOCUS = hex(0xFACC15);
    } else { // 0: Sala de Guerra (WAR) — padrão v0.7.0
        C_BG = hex(0x10141A); C_PANEL = hex(0x161C25); C_HEADER = hex(0x141922);
        C_CARD = hex(0x1C232E); C_CARD_TOP = hex(0x252E3C); C_CARD_FOCUS = hex(0x263244);
        C_BORDER = hex(0x374354); C_LINE = hex(0x2A3444); C_TAB = hex(0x202836); C_FOCUS = hex(0xEAB308);
    }
}

// ---------- fontes (stb_truetype, cache de texturas por texto) ----------
struct Font {
    std::vector<unsigned char> data;
    stbtt_fontinfo info{};
    bool ok = false;
    bool load(const char* path) {
        FILE* f = fopen(path, "rb");
        if (!f) return false;
        fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        if (n <= 0) { fclose(f); return false; }
        data.resize(size_t(n));
        ok = fread(data.data(), 1, size_t(n), f) == size_t(n) && stbtt_InitFont(&info, data.data(), 0);
        fclose(f);
        return ok;
    }
};
static Font g_fontDisplay, g_fontBody, g_fontBodyBold;
static SDL_Renderer* g_ren = nullptr;

struct TextTex { SDL_Texture* tex; int w, h; };
static std::map<std::string, TextTex> g_textCache;
static std::map<std::string, SDL_Texture*> g_sprites;
static SDL_Texture* g_circleTex = nullptr;
static SDL_Texture* g_ringTex = nullptr;
static SDL_Texture* g_bgTex = nullptr;
static Uint32 g_bgColorKey = 0;

static inline void ensurePrimitives() {
    if (!g_ren) return;
    if (!g_circleTex) {
        const int sz = 128;
        const double c = (sz - 1) * 0.5, rad = sz * 0.5 - 2.0;
        std::vector<Uint32> px(sz * sz, 0);
        for (int y = 0; y < sz; y++) {
            for (int x = 0; x < sz; x++) {
                double d = hypot(x - c, y - c);
                double a = std::max(0.0, std::min(1.0, rad + 1.0 - d));
                Uint8 A = Uint8(a * 255.0);
                px[y * sz + x] = (Uint32(A) << 24) | 0x00FFFFFFu;
            }
        }
        SDL_Surface* s = SDL_CreateRGBSurfaceFrom(px.data(), sz, sz, 32, sz * 4,
            0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (s) {
            g_circleTex = SDL_CreateTextureFromSurface(g_ren, s);
            SDL_FreeSurface(s);
            if (g_circleTex) SDL_SetTextureBlendMode(g_circleTex, SDL_BLENDMODE_BLEND);
        }
    }
    if (!g_ringTex) {
        const int sz = 128;
        const double c = (sz - 1) * 0.5, rOut = sz * 0.5 - 2.0, rIn = rOut - 7.5;
        std::vector<Uint32> px(sz * sz, 0);
        for (int y = 0; y < sz; y++) {
            for (int x = 0; x < sz; x++) {
                double d = hypot(x - c, y - c);
                double aOut = std::max(0.0, std::min(1.0, rOut + 1.0 - d));
                double aIn = std::max(0.0, std::min(1.0, d - rIn + 1.0));
                Uint8 A = Uint8(aOut * aIn * 255.0);
                px[y * sz + x] = (Uint32(A) << 24) | 0x00FFFFFFu;
            }
        }
        SDL_Surface* s = SDL_CreateRGBSurfaceFrom(px.data(), sz, sz, 32, sz * 4,
            0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (s) {
            g_ringTex = SDL_CreateTextureFromSurface(g_ren, s);
            SDL_FreeSurface(s);
            if (g_ringTex) SDL_SetTextureBlendMode(g_ringTex, SDL_BLENDMODE_BLEND);
        }
    }
}

static inline std::vector<unsigned int> utf8Decode(const std::string& s) {
    std::vector<unsigned int> out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) { out.push_back(c); i += 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) { out.push_back(((c & 0x1F) << 6) | (s[i+1] & 0x3F)); i += 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) { out.push_back(((c & 0x0F) << 12) | ((s[i+1] & 0x3F) << 6) | (s[i+2] & 0x3F)); i += 3; }
        else { out.push_back('?'); i += 1; }
    }
    return out;
}

static inline int textWidth(Font& font, const std::string& text, int px) {
    if (!font.ok || text.empty()) return 0;
    auto cps = utf8Decode(text);
    float scale = stbtt_ScaleForPixelHeight(&font.info, float(px));
    int width = 0;
    for (size_t i = 0; i < cps.size(); i++) {
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&font.info, int(cps[i]), &adv, &lsb);
        width += int(adv * scale);
        if (i + 1 < cps.size())
            width += int(stbtt_GetCodepointKernAdvance(&font.info, int(cps[i]), int(cps[i+1])) * scale);
    }
    return width + 4;
}

static inline TextTex renderText(Font& font, const std::string& text, int px, Color col) {
    if (!font.ok || !g_ren || text.empty()) return {nullptr, 0, 0};
    std::string key = std::to_string(px) + "|" + std::to_string((&font == &g_fontDisplay) ? 0 : (&font == &g_fontBody) ? 1 : 2)
        + "|" + std::to_string((col.r << 16) | (col.g << 8) | col.b) + "|" + text;
    auto it = g_textCache.find(key);
    if (it != g_textCache.end()) return it->second;
    if (g_textCache.size() > 700) {
        for (auto& kv : g_textCache) if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
        g_textCache.clear();
    }
    auto cps = utf8Decode(text);
    float scale = stbtt_ScaleForPixelHeight(&font.info, float(px));
    int ascent = 0, descent = 0, lineGap = 0;
    stbtt_GetFontVMetrics(&font.info, &ascent, &descent, &lineGap);
    int baseline = int(ascent * scale);
    int height = int((ascent - descent) * scale) + 2;
    int width = 0;
    for (size_t i = 0; i < cps.size(); i++) {
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&font.info, int(cps[i]), &adv, &lsb);
        width += int(adv * scale);
        if (i + 1 < cps.size())
            width += int(stbtt_GetCodepointKernAdvance(&font.info, int(cps[i]), int(cps[i+1])) * scale);
    }
    width += 4;
    if (width <= 0 || height <= 0 || width > 4096 || height > 512) return {nullptr, 0, 0};
    std::vector<Uint32> pixels(size_t(width) * size_t(height), 0);
    int x = 2;
    for (size_t i = 0; i < cps.size(); i++) {
        int gw = 0, gh = 0, gx = 0, gy = 0;
        unsigned char* bmp = stbtt_GetCodepointBitmap(&font.info, scale, scale, int(cps[i]), &gw, &gh, &gx, &gy);
        if (bmp) {
            for (int yy = 0; yy < gh; yy++)
                for (int xx = 0; xx < gw; xx++) {
                    int dx = x + gx + xx, dy = baseline + gy + yy;
                    if (dx < 0 || dy < 0 || dx >= width || dy >= height) continue;
                    Uint8 a = bmp[yy * gw + xx];
                    if (!a) continue;
                    Uint32& dst = pixels[size_t(dy) * size_t(width) + size_t(dx)];
                    Uint8 da = Uint8(dst >> 24);
                    Uint8 na = a > da ? a : da;
                    dst = (Uint32(na) << 24) | (Uint32(col.r) << 16) | (Uint32(col.g) << 8) | col.b;
                }
            stbtt_FreeBitmap(bmp, nullptr);
        }
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&font.info, int(cps[i]), &adv, &lsb);
        x += int(adv * scale);
        if (i + 1 < cps.size())
            x += int(stbtt_GetCodepointKernAdvance(&font.info, int(cps[i]), int(cps[i+1])) * scale);
    }
    SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(pixels.data(), width, height, 32, width * 4,
        0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    SDL_Texture* tex = surf ? SDL_CreateTextureFromSurface(g_ren, surf) : nullptr;
    if (surf) SDL_FreeSurface(surf);
    if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    TextTex tt{tex, width, height};
    g_textCache[key] = tt;
    return tt;
}

static inline void drawText(Font& font, const std::string& text, int px, Color col, int x, int y, int align = 0) {
    if (text.empty()) return;
    TextTex tt = renderText(font, text, px, col);
    if (!tt.tex) return;
    int dx = align == 1 ? x - tt.w / 2 : align == 2 ? x - tt.w : x;
    SDL_Rect dst{dx, y - tt.h / 2, tt.w, tt.h};
    SDL_RenderCopy(g_ren, tt.tex, nullptr, &dst);
}

static inline void drawWrapped(Font& font, const std::string& text, int px, Color col, int x, int y, int maxW, int lineH, int align = 0) {
    std::string line, word;
    auto flush = [&]() { if (!line.empty()) { drawText(font, line, px, col, x, y, align); y += lineH; line.clear(); } };
    for (size_t i = 0; i <= text.size(); i++) {
        if (i == text.size() || text[i] == ' ') {
            std::string test = line.empty() ? word : line + " " + word;
            if (textWidth(font, test, px) > maxW && !line.empty()) { flush(); line = word; }
            else line = test;
            word.clear();
        } else word += text[i];
    }
    flush();
}

// ---------- formas anti-aliased via GPU (zero serrilhado!) ----------
static int g_shakeOx = 0, g_shakeOy = 0;
static inline void setColor(Color c) { SDL_SetRenderDrawColor(g_ren, c.r, c.g, c.b, c.a); }

static inline void fillCircle(int cx, int cy, int r, Color c) {
    if (r <= 0 || !g_ren) return;
    ensurePrimitives();
    cx += g_shakeOx; cy += g_shakeOy;
    if (g_circleTex) {
        SDL_SetTextureColorMod(g_circleTex, c.r, c.g, c.b);
        SDL_SetTextureAlphaMod(g_circleTex, c.a);
        SDL_Rect dst{cx - r, cy - r, r * 2, r * 2};
        SDL_RenderCopy(g_ren, g_circleTex, nullptr, &dst);
        return;
    }
    setColor(c);
    SDL_Rect fb{cx - r, cy - r, r * 2, r * 2};
    SDL_RenderFillRect(g_ren, &fb);
}

static inline void strokeCircle(int cx, int cy, int r, int thick, Color c) {
    if (r <= 0 || !g_ren) return;
    (void)thick;
    ensurePrimitives();
    cx += g_shakeOx; cy += g_shakeOy;
    if (g_ringTex) {
        SDL_SetTextureColorMod(g_ringTex, c.r, c.g, c.b);
        SDL_SetTextureAlphaMod(g_ringTex, c.a);
        SDL_Rect dst{cx - r, cy - r, r * 2, r * 2};
        SDL_RenderCopy(g_ren, g_ringTex, nullptr, &dst);
    }
}

static inline void drawHoldRing(int cx, int cy, int r, double progress, Color accent) {
    fillCircle(cx, cy, r + 9, C_HEADER);
    strokeCircle(cx, cy, r + 2, 5, C_BORDER);
    double clamped = std::max(0.0, std::min(1.0, progress));
    if (clamped > 0.01) {
        int steps = std::max(18, int(clamped * 96));
        for (int i = 0; i <= steps; i++) {
            double a = -1.5707963 + (2.0 * 3.14159265 * clamped * i) / steps;
            fillCircle(cx + int(cos(a) * r), cy + int(sin(a) * r), 4, accent);
        }
    }
    drawText(g_fontDisplay, "A", 36, clamped > 0.05 ? accent : C_TEXT, cx + g_shakeOx, cy + 1 + g_shakeOy, 1);
}

static inline void roundedRect(int x, int y, int w, int h, int r, Color fill, Color border, int borderW = 2) {
    if (w <= 0 || h <= 0 || !g_ren) return;
    if (borderW > 0) {
        roundedRect(x - borderW, y - borderW, w + 2 * borderW, h + 2 * borderW, r + borderW, border, border, 0);
    }
    ensurePrimitives();
    r = std::min(r, std::min(w / 2, h / 2));
    int rx = x + g_shakeOx, ry = y + g_shakeOy;
    setColor(fill);
    SDL_Rect mid{rx + r, ry, w - 2 * r, h}; SDL_RenderFillRect(g_ren, &mid);
    SDL_Rect left{rx, ry + r, r, h - 2 * r}; SDL_RenderFillRect(g_ren, &left);
    SDL_Rect right{rx + w - r, ry + r, r, h - 2 * r}; SDL_RenderFillRect(g_ren, &right);
    if (r > 0 && g_circleTex) {
        SDL_SetTextureColorMod(g_circleTex, fill.r, fill.g, fill.b);
        SDL_SetTextureAlphaMod(g_circleTex, fill.a);
        SDL_Rect sTL{0, 0, 64, 64}, dTL{rx, ry, r, r};
        SDL_Rect sTR{64, 0, 64, 64}, dTR{rx + w - r, ry, r, r};
        SDL_Rect sBL{0, 64, 64, 64}, dBL{rx, ry + h - r, r, r};
        SDL_Rect sBR{64, 64, 64, 64}, dBR{rx + w - r, ry + h - r, r, r};
        SDL_RenderCopy(g_ren, g_circleTex, &sTL, &dTL);
        SDL_RenderCopy(g_ren, g_circleTex, &sTR, &dTR);
        SDL_RenderCopy(g_ren, g_circleTex, &sBL, &dBL);
        SDL_RenderCopy(g_ren, g_circleTex, &sBR, &dBR);
    }
}

// Cantoneiras de mira tática animada (estilo Metal Gear / XCOM)
static inline void drawTacticalCorners(int x, int y, int w, int h, int len, Color c, int thick = 3) {
    if (!g_ren) return;
    int rx = x + g_shakeOx, ry = y + g_shakeOy;
    setColor(c);
    SDL_Rect r1{rx, ry, len, thick}; SDL_RenderFillRect(g_ren, &r1);
    SDL_Rect r2{rx, ry, thick, len}; SDL_RenderFillRect(g_ren, &r2);
    SDL_Rect r3{rx + w - len, ry, len, thick}; SDL_RenderFillRect(g_ren, &r3);
    SDL_Rect r4{rx + w - thick, ry, thick, len}; SDL_RenderFillRect(g_ren, &r4);
    SDL_Rect r5{rx, ry + h - thick, len, thick}; SDL_RenderFillRect(g_ren, &r5);
    SDL_Rect r6{rx, ry + h - len, thick, len}; SDL_RenderFillRect(g_ren, &r6);
    SDL_Rect r7{rx + w - len, ry + h - thick, len, thick}; SDL_RenderFillRect(g_ren, &r7);
    SDL_Rect r8{rx + w - thick, ry + h - len, thick, len}; SDL_RenderFillRect(g_ren, &r8);
}

static inline void focusGlow(int x, int y, int w, int h, int r, Color accent = C_FOCUS) {
    // Sombra projetada suave + moldura tática elegante (sem halo neon exagerado)
    roundedRect(x + 4, y + 6, w, h, r, {0, 0, 0, 110}, {0, 0, 0, 0}, 0);
    Color c = accent; c.a = 42;
    roundedRect(x - 4, y - 4, w + 8, h + 8, r + 4, c, c, 0);
    drawTacticalCorners(x - 7, y - 7, w + 14, h + 14, 16, accent, 3);
}

struct FxEngine {
    struct Ring { int cx, cy; double maxR, age, dur; Color col; };
    struct Part { double x, y, vx, vy, age, dur; int sz; Color col; };
    std::vector<Ring> rings;
    std::vector<Part> parts;
    double shakeAmp = 0, shakeAge = 0, shakeDur = 0;

    void pulse(int cx, int cy, Color col, double maxR = 96, double dur = 0.40) {
        if (rings.size() > 16) rings.erase(rings.begin());
        rings.push_back({cx, cy, maxR, 0.0, dur, col});
    }
    void shake(double amp = 10.0, double dur = 0.30) {
        shakeAmp = amp; shakeAge = 0.0; shakeDur = dur;
    }
    void burst(int cx, int cy, Color col, int count = 36) {
        parts.clear();
        for (int i = 0; i < count; i++) {
            double ang = (2.0 * 3.14159265 * i) / count + (i % 3) * 0.12;
            double spd = 120.0 + (i % 5) * 55.0;
            Color c = (i % 3 == 0) ? C_FOCUS : col;
            parts.push_back({double(cx), double(cy), cos(ang) * spd, sin(ang) * spd - 60.0,
                             0.0, 1.0 + (i % 4) * 0.25, 4 + (i % 3) * 2, c});
        }
    }
    void update(double dt) {
        if (shakeDur > 0 && shakeAge < shakeDur) {
            shakeAge += dt;
            double k = 1.0 - std::min(1.0, shakeAge / shakeDur);
            g_shakeOx = int(sin(shakeAge * 58.0) * shakeAmp * k);
            g_shakeOy = int(cos(shakeAge * 47.0) * shakeAmp * 0.6 * k);
        } else { g_shakeOx = 0; g_shakeOy = 0; }
        for (size_t i = 0; i < rings.size(); ) {
            rings[i].age += dt;
            if (rings[i].age >= rings[i].dur) rings.erase(rings.begin() + i);
            else ++i;
        }
        for (size_t i = 0; i < parts.size(); ) {
            parts[i].age += dt;
            parts[i].x += parts[i].vx * dt;
            parts[i].y += parts[i].vy * dt;
            parts[i].vy += 240.0 * dt;
            if (parts[i].age >= parts[i].dur) parts.erase(parts.begin() + i);
            else ++i;
        }
    }
    void render() {
        int savedOx = g_shakeOx, savedOy = g_shakeOy;
        g_shakeOx = 0; g_shakeOy = 0;
        for (auto& r : rings) {
            double p = r.age / r.dur;
            Color c = r.col; c.a = Uint8(180 * (1.0 - p));
            strokeCircle(r.cx, r.cy, int(18 + r.maxR * p), 3, c);
        }
        for (auto& pt : parts) {
            double p = pt.age / pt.dur;
            Color c = pt.col; c.a = Uint8(230 * (1.0 - p));
            fillCircle(int(pt.x), int(pt.y), std::max(2, pt.sz / 2), c);
        }
        g_shakeOx = savedOx; g_shakeOy = savedOy;
    }
};
static FxEngine g_fx;

// ---------- sprites (cache sob demanda + limpeza na saída) ----------
static inline SDL_Texture* sprite(const std::string& name) {
    auto it = g_sprites.find(name);
    if (it != g_sprites.end()) return it->second;
    std::string path = "romfs:/sprites/" + name + ".png";
    int w = 0, h = 0, comp = 0;
    unsigned char* px = stbi_load(path.c_str(), &w, &h, &comp, 4);
    SDL_Texture* tex = nullptr;
    if (px && w > 0 && h > 0 && w <= 1024 && h <= 1024) {
        SDL_Surface* s = SDL_CreateRGBSurfaceFrom(px, w, h, 32, w * 4,
            0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
        tex = s ? SDL_CreateTextureFromSurface(g_ren, s) : nullptr;
        if (s) SDL_FreeSurface(s);
        stbi_image_free(px);
        if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    }
    g_sprites[name] = tex;
    return tex;
}

static inline void drawSprite(const std::string& name, int x, int y, int size) {
    SDL_Texture* t = sprite(name);
    if (!t) return;
    SDL_Rect dst{x, y, size, size};
    SDL_RenderCopy(g_ren, t, nullptr, &dst);
}

static inline void drawSpriteRect(const std::string& name, int x, int y, int w, int h) {
    SDL_Texture* t = sprite(name);
    if (!t || w <= 0 || h <= 0) return;
    SDL_Rect dst{x, y, w, h};
    SDL_RenderCopy(g_ren, t, nullptr, &dst);
}

// Fundo pré-renderizado estilo Mesa Tática / Sala de Guerra (grafite + aço escovado + holofote)
static inline void rebuildBgTex() {
    if (!g_ren) return;
    Uint32 key = (Uint32(C_BG.r) << 16) | (Uint32(C_BG.g) << 8) | Uint32(C_BG.b);
    if (g_bgTex && g_bgColorKey == key) return;
    if (g_bgTex) { SDL_DestroyTexture(g_bgTex); g_bgTex = nullptr; }
    const int bw = 320, bh = 180;
    std::vector<Uint32> px(size_t(bw) * size_t(bh));
    for (int y = 0; y < bh; y++) {
        double ty = double(y) / double(bh);
        for (int x = 0; x < bw; x++) {
            double tx = double(x) / double(bw);
            // Holofote tático suave no centro da mesa + vinheta nos cantos
            double dxC = (tx - 0.5) * 1.45, dyC = (ty - 0.45);
            double dC = sqrt(dxC * dxC + dyC * dyC);
            double spot = std::max(0.0, 1.0 - dC * 0.92);
            double vmul = 0.72 + 0.52 * spot;
            // Textura sutil de aço escovado (micro-ruído horizontal determinístico)
            unsigned hval = unsigned(x * 73856093u ^ y * 19349663u);
            double grain = (double(hval & 15u) - 7.5) * 0.35;
            double r = C_BG.r * vmul + grain;
            double g = C_BG.g * vmul + grain;
            double b = C_BG.b * vmul + grain + 3.0 * spot;
            // Luz ambiente tática azul (esquerda) e carmesim (direita) muito sutil
            double dxL = (tx - 0.08) * 1.77, dyL = (ty - 0.14);
            double dL = sqrt(dxL * dxL + dyL * dyL);
            if (dL < 0.72) {
                double k = (1.0 - dL / 0.72); k = k * k * 0.14;
                r += 29.0 * k; g += 155.0 * k; b += 240.0 * k;
            }
            double dxR = (tx - 0.92) * 1.77, dyR = (ty - 0.14);
            double dR = sqrt(dxR * dxR + dyR * dyR);
            if (dR < 0.72) {
                double k = (1.0 - dR / 0.72); k = k * k * 0.14;
                r += 220.0 * k; g += 38.0 * k; b += 38.0 * k;
            }
            Uint8 R = Uint8(std::min(255.0, std::max(0.0, r)));
            Uint8 G = Uint8(std::min(255.0, std::max(0.0, g)));
            Uint8 B = Uint8(std::min(255.0, std::max(0.0, b)));
            px[size_t(y) * size_t(bw) + size_t(x)] =
                (0xFFu << 24) | (Uint32(R) << 16) | (Uint32(G) << 8) | Uint32(B);
        }
    }
    SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(px.data(), bw, bh, 32, bw * 4,
        0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    if (surf) {
        g_bgTex = SDL_CreateTextureFromSurface(g_ren, surf);
        SDL_FreeSurface(surf);
    }
    g_bgColorKey = key;
}

static inline void uiShutdown() {
    if (g_circleTex) { SDL_DestroyTexture(g_circleTex); g_circleTex = nullptr; }
    if (g_ringTex) { SDL_DestroyTexture(g_ringTex); g_ringTex = nullptr; }
    if (g_bgTex) { SDL_DestroyTexture(g_bgTex); g_bgTex = nullptr; }
    for (auto& kv : g_textCache) if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    g_textCache.clear();
    for (auto& kv : g_sprites) if (kv.second) SDL_DestroyTexture(kv.second);
    g_sprites.clear();
}

// ---------- Relógio do Sistema (HH:MM) estilo Nintendo Switch ----------
static inline std::string currentClockHHMM() {
    time_t now = time(nullptr);
    struct tm lt{};
    localtime_r(&now, &lt);
    char buf[16];
    snprintf(buf, sizeof(buf), "%02d:%02d", lt.tm_hour, lt.tm_min);
    return buf;
}

// ---------- badges limpos estilo Console Pro 3m+ (zero pixelação!) ----------
static inline Color tokenAccent(const std::string& tok) {
    if (tok == "A" || tok == "+") return C_GREEN;
    if (tok == "B") return C_SPY;
    if (tok == "X") return C_AMBER;
    if (tok == "Y") return hex(0xA855F7);
    if (tok == "L" || tok == "R" || tok == "L/R") return C_CMD;
    return C_FOCUS;
}

static inline void drawButtonCross(int cx, int cy, char letter, int r = 15, Color accent = C_FOCUS) {
    fillCircle(cx, cy, r + 2, C_DARK);
    fillCircle(cx, cy, r, accent);
    drawText(g_fontBodyBold, std::string(1, letter), r + 5, C_DARK, cx, cy + 1, 1);
}

static inline void drawShoulderIcon(int cx, int cy, const std::string& label, Color accent = C_CMD) {
    int w = label.size() > 1 ? 52 : 34;
    roundedRect(cx - w / 2, cy - 13, w, 26, 9, accent, C_DARK, 1);
    drawText(g_fontBodyBold, label, 15, C_DARK, cx, cy + 1, 1);
}

static inline void drawDpadIcon(int cx, int cy, Color accent = C_FOCUS) {
    roundedRect(cx - 5, cy - 13, 10, 26, 4, accent, accent, 0);
    roundedRect(cx - 13, cy - 5, 26, 10, 4, accent, accent, 0);
    fillCircle(cx, cy, 3, C_DARK);
}

static inline int measureButtonPill(const std::string& tok, const std::string& label) {
    int iconW = (tok == "Segurar A") ? 96 : (tok == "L/R" ? 54 : (tok == "D-Pad" ? 34 : 32));
    int textW = textWidth(g_fontBodyBold, label, 17);
    return 14 + iconW + 8 + textW + 16;
}

static inline void drawButtonPill(int x, int y, const std::string& tok, const std::string& label,
                                  bool isPrimary = false, double t = 0.0) {
    int pw = measureButtonPill(tok, label);
    Color acc = tokenAccent(tok);
    Color bg = isPrimary ? hex(0x113621) : hex(0x1A222E);
    Color bd = isPrimary ? C_GREEN : C_BORDER;
    int bw = isPrimary ? 2 : 1;
    if (isPrimary) {
        double pulse = 0.72 + 0.28 * sin(t * 4.5);
        Color glow = C_GREEN; glow.a = Uint8(55 * pulse);
        roundedRect(x - 3, y - 3, pw + 6, 44, 21, glow, glow, 0);
    }
    roundedRect(x, y, pw, 38, 19, bg, bd, bw);
    int cy = y + 19;
    int tx = x + 14;
    if (tok.size() == 1 && (tok[0] == 'A' || tok[0] == 'B' || tok[0] == 'X' || tok[0] == 'Y' || tok[0] == '+' || tok[0] == '-')) {
        fillCircle(tx + 13, cy, 13, acc);
        drawText(g_fontBodyBold, tok, 16, C_DARK, tx + 13, cy + 1, 1);
        tx += 32;
    } else if (tok == "L" || tok == "R" || tok == "L/R") {
        drawShoulderIcon(tx + 24, cy, tok, acc);
        tx += 54;
    } else if (tok == "D-Pad") {
        drawDpadIcon(tx + 15, cy, acc);
        tx += 34;
    } else if (tok == "Segurar A") {
        fillCircle(tx + 13, cy, 13, C_FOCUS);
        drawText(g_fontBodyBold, "A", 16, C_DARK, tx + 13, cy + 1, 1);
        drawText(g_fontBodyBold, "segure", 14, C_FOCUS, tx + 30, cy + 1);
        tx += 96;
    } else {
        drawText(g_fontBodyBold, tok, 15, acc, tx + 13, cy + 1, 1);
        tx += 32;
    }
    drawText(g_fontBodyBold, label, 17, isPrimary ? hex(0xDCFCE7) : C_TEXT, tx + 4, cy + 1);
}

static inline void drawFooter(const std::vector<std::pair<std::string, std::string>>& items,
                              int primaryIdx = -1, double t = 0.0) {
    int y = 634;
    roundedRect(64, y, 1152, 50, 16, hex(0x0D1219, 242), C_BORDER, 2);
    int totalW = 0;
    const int gap = 12;
    for (size_t i = 0; i < items.size(); i++) {
        totalW += measureButtonPill(items[i].first, items[i].second);
        if (i + 1 < items.size()) totalW += gap;
    }
    int x = (W - totalW) / 2;
    for (size_t i = 0; i < items.size(); i++) {
        drawButtonPill(x, y + 6, items[i].first, items[i].second, int(i) == primaryIdx, t);
        x += measureButtonPill(items[i].first, items[i].second) + gap;
    }
}

static inline void drawWifiIcon(int cx, int cy, Color c, bool slash) {
    for (int i = 0; i < 3; i++) {
        int r = 7 + i * 7;
        for (double a = -2.35; a <= -0.79; a += 0.10) {
            fillCircle(cx + int(cos(a) * r), cy + 8 + int(sin(a) * r), 2, c);
        }
    }
    fillCircle(cx, cy + 8, 3, c);
    if (slash) {
        for (int i = -12; i <= 12; i += 3) fillCircle(cx + i, cy - i / 2, 2, C_SPY);
    }
}

static inline void drawPadIcon(int cx, int cy, int scale, Color c, bool pair) {
    int w = 34 * scale, h = 20 * scale;
    roundedRect(cx - w / 2, cy - h / 2, w, h, 9 * scale, C_CARD, c, 2);
    fillCircle(cx - w / 4, cy, 3 * scale, c);
    fillCircle(cx + w / 4, cy - 4 * scale, 3 * scale, C_FOCUS);
    fillCircle(cx + w / 4 + 7 * scale, cy + 2 * scale, 3 * scale, C_SPY);
    if (pair) drawText(g_fontBodyBold, "x2", 16, c, cx + w / 2 + 16, cy);
}

// Fundo dinâmico por fase: mood 0=normal, 1=azul ops, 2=alerta vermelho, 3=tiro final, 4=ouro
static inline void drawBackdrop(double t = 0.0, int mood = 0) {
    rebuildBgTex();
    if (g_bgTex) {
        SDL_Rect dst{0, 0, W, H};
        SDL_RenderCopy(g_ren, g_bgTex, nullptr, &dst);
    } else {
        setColor(C_BG); SDL_RenderClear(g_ren);
    }
    // Marcações sutis de mesa tática (cantoneiras da sala de comando + coordenadas)
    drawTacticalCorners(28, 22, W - 56, H - 44, 22, {80, 96, 118, 70}, 2);
    if (mood == 1) {
        setColor({29, 155, 240, 18}); SDL_Rect r{0, 0, W, H}; SDL_RenderFillRect(g_ren, &r);
    } else if (mood == 2) {
        Uint8 a = Uint8(22 + 10 * sin(t * 3.5));
        setColor({220, 38, 38, a}); SDL_Rect r{0, 0, W, H}; SDL_RenderFillRect(g_ren, &r);
    } else if (mood == 3) {
        Uint8 a = Uint8(110 + 30 * sin(t * 5.0));
        setColor({18, 4, 6, a}); SDL_Rect r{0, 0, W, H}; SDL_RenderFillRect(g_ren, &r);
    } else if (mood == 4) {
        setColor({234, 179, 8, 16}); SDL_Rect r{0, 0, W, H}; SDL_RenderFillRect(g_ren, &r);
    }
    // Poeira tática sutil
    for (int i = 0; i < 12; i++) {
        double px = fmod(i * 211.0 + t * (6.0 + (i % 4) * 2.0), double(W));
        double py = fmod(i * 113.0 + sin(t * 0.6 + i) * 18.0 + H, double(H));
        Color dc = (i % 3 == 0) ? C_RES : ((i % 3 == 1) ? C_SPY : C_FOCUS);
        dc.a = Uint8(30 + (i % 3) * 12);
        fillCircle(int(px), int(py), 2, dc);
    }
}

static inline void drawPanelShell(const std::string& title, const std::string& sub, const char* version) {
    roundedRect(64, 38, 1152, 586, 18, C_PANEL, C_BORDER, 2);
    drawTacticalCorners(70, 44, 1140, 574, 14, C_LINE, 2);
    drawText(g_fontDisplay, title, 34, C_TEXT, 94, 78);
    if (!sub.empty()) drawText(g_fontBody, sub, 18, C_TEXT2, 94, 112);
    std::string meta = currentClockHHMM() + "   •   v" + std::string(version);
    drawText(g_fontBodyBold, meta, 16, C_MUTED, 1184, 78, 2);
}

static inline void drawScreenFade(double age) {
    const double dur = 0.22;
    if (age < 0.0 || age >= dur) return;
    double k = 1.0 - (age / dur);
    setColor({8, 10, 14, Uint8(k * 165)});
    SDL_Rect full{0, 0, W, H};
    SDL_RenderFillRect(g_ren, &full);
}
