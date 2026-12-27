// ui_gfx.h — Motor Gráfico AAA 60fps para Nintendo Switch OLED (v0.8.0 — Redesign Visual).
// Arquitetura Híbrida (SPEC-DESIGN-v0.8.0.md + 10 Fotos de Referência):
//  - Fundos reais 1280x720 em romfs:/backgrounds/ (bg_tactical, bg_warroom, bg_red_alert)
//    com fallback procedural automático (nunca trava se algum PNG faltar).
//  - Primitivas anti-aliased por GPU (g_circleTex / g_ringTex) + painéis metálicos rebitados,
//    Dog Tags verticais (#01..#10), banners chanfrados de alto impacto, switches reais
//    LIGADO/DESLIGADO, cantoneiras douradas de mira e rodapé fixo estilo Switch Pro.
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
#include "ui_theme.h"

static const int W = UiTheme::SCREEN_W, H = UiTheme::SCREEN_H;

static std::string g_romfsPrefix = "romfs:/";

// ---------- Paleta & Tokens Visuais exatos do :root (v1.6 — definidos em ui_theme.h) ----------
static Color C_BG = hex(UiTheme::HEX_BG), C_CARD = hex(UiTheme::HEX_CARD), C_CARD_TOP = hex(UiTheme::HEX_CARD_TOP),
    C_CARD_FOCUS = hex(UiTheme::HEX_CARD_TOP), C_BORDER = hex(UiTheme::HEX_BORDER), C_FOCUS = hex(UiTheme::HEX_FOCUS),
    C_HEADER = hex(UiTheme::HEX_HEADER), C_TAB = hex(UiTheme::HEX_CARD), C_PANEL = hex(UiTheme::HEX_PANEL), C_LINE = hex(UiTheme::HEX_BORDER);
static const Color C_RES = hex(UiTheme::HEX_RES), C_RES_DEEP = hex(UiTheme::HEX_RES_DEEP), C_CMD = hex(UiTheme::HEX_CMD),
    C_ACCENT = hex(UiTheme::HEX_ACCENT), C_SPY = hex(UiTheme::HEX_SPY), C_SPY_DEEP = hex(UiTheme::HEX_SPY_DEEP),
    C_TEXT = hex(UiTheme::HEX_TEXT), C_TEXT2 = hex(UiTheme::HEX_TEXT2), C_MUTED = hex(UiTheme::HEX_MUTED),
    C_GREEN = hex(UiTheme::HEX_GREEN), C_DARK = hex(UiTheme::HEX_DARK), C_AMBER = hex(UiTheme::HEX_AMBER);

static const char* kThemeNames[4] = {
    "Sala de Guerra (v1.6)", "OLED Clássico", "Ano Novo Dourado", "Natal Festivo"
};
static const Color C_AVATAR[10] = {
    hex(0x3B82F6), hex(0x10B981), hex(0xF59E0B), hex(0xEC4899), hex(0x8B5CF6),
    hex(0x06B6D4), hex(0xF97316), hex(0x84CC16), hex(0xEF4444), hex(0x14B8A6),
};
static const char* kColorNames[10] = {
    "Azul", "Esmeralda", "Âmbar", "Rosa", "Violeta",
    "Ciano", "Laranja", "Lima", "Carmesim", "Turquesa"
};

static inline void applyTheme(int idx) {
    if (idx == 1) { // OLED Clássico
        C_BG = hex(0x060911); C_PANEL = hex(0x0C1424); C_HEADER = hex(0x0B1221);
        C_CARD = hex(0x111A2B); C_CARD_TOP = hex(0x18253D); C_CARD_FOCUS = hex(0x192A47);
        C_BORDER = hex(0x334766); C_LINE = hex(0x1E2D47); C_TAB = hex(0x1A253A); C_FOCUS = hex(0xEAF7FF);
    } else if (idx == 2) { // Ano Novo Dourado
        C_BG = hex(0x0B0A10); C_PANEL = hex(0x161320); C_HEADER = hex(0x12101B);
        C_CARD = hex(0x1E1A2A); C_CARD_TOP = hex(0x282236); C_CARD_FOCUS = hex(0x31273D);
        C_BORDER = hex(0x634C2C); C_LINE = hex(0x413322); C_TAB = hex(0x251E30); C_FOCUS = hex(0xEAF7FF);
    } else if (idx == 3) { // Natal Festivo
        C_BG = hex(0x08100B); C_PANEL = hex(0x101F17); C_HEADER = hex(0x0C1811);
        C_CARD = hex(0x162B20); C_CARD_TOP = hex(0x1E3A2C); C_CARD_FOCUS = hex(0x234433);
        C_BORDER = hex(0x34634A); C_LINE = hex(0x274B38); C_TAB = hex(0x1A3326); C_FOCUS = hex(0xEAF7FF);
    } else { // 0: Sala de Guerra (v1.6) — tokens exatos do :root
        C_BG = hex(0x0A0E14); C_PANEL = hex(0x111927); C_HEADER = hex(0x080C13);
        C_CARD = hex(0x16202F); C_CARD_TOP = hex(0x1C2C46); C_CARD_FOCUS = hex(0x1C2C46);
        C_BORDER = hex(0x2B3A4F); C_LINE = hex(0x2B3A4F); C_TAB = hex(0x16202F); C_FOCUS = hex(0xEAF7FF);
    }
}

// ---------- fontes (stb_truetype, 7 pesos exatos Saira Condensed + Barlow) ----------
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
static Font g_fontDisp600, g_fontDisp700, g_fontDisp800;
static Font g_fontUi500, g_fontUi600, g_fontUi700, g_fontUi800;
// Aliases compatíveis com telas ainda em conversão
static Font& g_fontDisplay = g_fontDisp800;
static Font& g_fontBodyBold = g_fontUi700;
static Font& g_fontBody = g_fontUi500;

static inline void loadAllFonts() {
    g_fontDisp600.load((g_romfsPrefix + "fonts/SairaCondensed-SemiBold.ttf").c_str());
    g_fontDisp700.load((g_romfsPrefix + "fonts/SairaCondensed-Bold.ttf").c_str());
    g_fontDisp800.load((g_romfsPrefix + "fonts/SairaCondensed-ExtraBold.ttf").c_str());
    g_fontUi500.load((g_romfsPrefix + "fonts/Barlow-Medium.ttf").c_str());
    g_fontUi600.load((g_romfsPrefix + "fonts/Barlow-SemiBold.ttf").c_str());
    g_fontUi700.load((g_romfsPrefix + "fonts/Barlow-Bold.ttf").c_str());
    g_fontUi800.load((g_romfsPrefix + "fonts/Barlow-ExtraBold.ttf").c_str());
}

static SDL_Renderer* g_ren = nullptr;

struct TextTex { SDL_Texture* tex; int w, h; };
static std::map<std::string, TextTex> g_textCache;
static std::map<std::string, SDL_Texture*> g_sprites;
static std::map<std::string, SDL_Texture*> g_backgrounds;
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

static float g_fontScale = 1.0f; // 1.5f na Dock (1080p nativo na TV), 1.0f no Portátil (720p OLED)

static inline void clearTextCache() {
    for (auto& kv : g_textCache) if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    g_textCache.clear();
}

static inline TextTex renderText(Font& font, const std::string& text, int px, Color col) {
    if (!font.ok || !g_ren || text.empty()) return {nullptr, 0, 0};
    float fs = std::max(1.0f, std::min(2.0f, g_fontScale));
    int rpx = std::max(8, int(round(px * fs)));
    char fbuf[32]; snprintf(fbuf, sizeof(fbuf), "%p", (const void*)&font);
    std::string key = std::to_string(rpx) + "|" + std::string(fbuf)
        + "|" + std::to_string((col.r << 16) | (col.g << 8) | col.b) + "|" + text;
    auto it = g_textCache.find(key);
    if (it != g_textCache.end()) return it->second;
    if (g_textCache.size() > 750) clearTextCache();
    auto cps = utf8Decode(text);
    float scale = stbtt_ScaleForPixelHeight(&font.info, float(rpx));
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
    TextTex tt{tex, int(round(width / fs)), int(round(height / fs))};
    g_textCache[key] = tt;
    return tt;
}

static inline void drawText(Font& font, const std::string& text, int px, Color col, int x, int y, int align = 0) {
    if (text.empty()) return;
    TextTex tt = renderText(font, text, px, col);
    if (!tt.tex) return;
    SDL_SetTextureAlphaMod(tt.tex, col.a);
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

// Nome/texto longo: encolhe a fonte até caber em UMA linha — nunca corta letras.
static inline int fitFontPx(Font& font, const std::string& text, int startPx, int maxW, int minPx = 14) {
    int px = startPx;
    while (px > minPx && textWidth(font, text, px) > maxW) px -= 2;
    return px;
}
static inline void drawTextFit(Font& font, const std::string& text, int startPx, Color col,
                               int x, int y, int maxW, int align = 0, int minPx = 14) {
    drawText(font, text, fitFontPx(font, text, startPx, maxW, minPx), col, x, y, align);
}
// Nome do jogador: protagonista do card (>= FONT_NAME_MIN sempre que couber).
static inline void drawPlayerName(const std::string& name, int startPx, Color col,
                                  int x, int y, int maxW, int align = 0) {
    drawTextFit(g_fontDisp800, name, std::max(startPx, UiTheme::FONT_NAME_MIN), col, x, y, maxW, align, 16);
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

// Cantoneiras de mira tática animada (SPEC 4.1 — 4 cantoneiras em "L" + pulso suave)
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

static inline void focusGlow(int x, int y, int w, int h, int r, Color accent = C_FOCUS, double /*t*/ = 0.0) {
    // Foco AAA v1.6: sombra deslocada + 4 cantoneiras táticas 22px afastadas 9px (SEM barra amarela!)
    roundedRect(x + 2, y + 12, w, h, r, {0, 0, 0, 155}, {0, 0, 0, 0}, 0);
    drawTacticalCorners(x - 9, y - 9, w + 18, h + 18, 22, accent, 3);
}

// Retângulo arredondado com degradê linear vertical (2 cores) + borda nítida (100% compatível SDL2)
static inline void roundedRectGrad(int x, int y, int w, int h, int r, Color topCol, Color botCol,
                                   Color border, int borderW = 2, Uint8 alpha = 255) {
    if (w <= 0 || h <= 0 || !g_ren) return;
    if (borderW > 0) {
        Color bd = border; bd.a = Uint8((int(border.a) * int(alpha)) / 255);
        roundedRect(x - borderW, y - borderW, w + 2 * borderW, h + 2 * borderW, r + borderW, bd, bd, 0);
    }
    r = std::min(r, std::min(w / 2, h / 2));
    int rx = x + g_shakeOx, ry = y + g_shakeOy;
    for (int row = 0; row < h; row++) {
        int inset = 0;
        if (r > 0) {
            if (row < r) {
                double dy = double(r) - (double(row) + 0.5);
                inset = int(ceil(double(r) - sqrt(std::max(0.0, double(r * r) - dy * dy))));
            } else if (row >= h - r) {
                double dy = (double(row) + 0.5) - double(h - r);
                inset = int(ceil(double(r) - sqrt(std::max(0.0, double(r * r) - dy * dy))));
            }
        }
        double f = (h > 1) ? double(row) / double(h - 1) : 0.0;
        Color c{
            Uint8(topCol.r + (botCol.r - topCol.r) * f),
            Uint8(topCol.g + (botCol.g - topCol.g) * f),
            Uint8(topCol.b + (botCol.b - topCol.b) * f),
            Uint8((int(topCol.a + (botCol.a - topCol.a) * f) * int(alpha)) / 255)
        };
        setColor(c);
        SDL_Rect line{rx + inset, ry + row, std::max(0, w - 2 * inset), 1};
        if (line.w > 0) SDL_RenderFillRect(g_ren, &line);
    }
}

// Grade tática interna 32px para artes dos cards (Home / Setup)
static inline void drawSceneGrid(int x, int y, int w, int h, int step = 32, Color c = hex(0x3A506E, 56)) {
    if (!g_ren || w <= 0 || h <= 0) return;
    int rx = x + g_shakeOx, ry = y + g_shakeOy;
    setColor(c);
    for (int gx = step; gx < w; gx += step) {
        SDL_Rect vl{rx + gx, ry, 1, h}; SDL_RenderFillRect(g_ren, &vl);
    }
    for (int gy = step; gy < h; gy += step) {
        SDL_Rect hl{rx, ry + gy, w, 1}; SDL_RenderFillRect(g_ren, &hl);
    }
}

// Rebites metálicos sutis nos 4 cantos de painéis AAA (Foto1 / Foto5)
static inline void drawMetalRivets(int x, int y, int w, int h) {
    Color rv = hex(0x64748B, 170);
    fillCircle(x + 11, y + 11, 3, rv);
    fillCircle(x + w - 11, y + 11, 3, rv);
    fillCircle(x + 11, y + h - 11, 3, rv);
    fillCircle(x + w - 11, y + h - 11, 3, rv);
}

// Placa militar Dog Tag pendurada no card (Foto2 / Foto8)
static inline void drawDogTag(int x, int y, const std::string& label, bool isGold) {
    Color bg = isGold ? hex(0x85641A) : hex(0x475569);
    Color bd = isGold ? C_FOCUS : hex(0x94A3B8);
    Color tx = isGold ? hex(0xFEF08A) : C_TEXT;
    // Corrente superior sutil
    fillCircle(x + 16, y - 4, 2, bd);
    fillCircle(x + 16, y + 1, 2, bd);
    roundedRect(x, y + 4, 34, 44, 8, bg, bd, 2);
    fillCircle(x + 17, y + 12, 3, C_DARK);
    drawText(g_fontBodyBold, label, 15, tx, x + 17, y + 32, 1);
}

// Cabeçalho aberto de alto impacto (sem caixote pesado — brilho sutil + tipografia grande + linha fina)
static inline void drawImpactBanner(int cx, int y, int w, int h, Color /*bg*/, Color accent,
                                    const std::string& title, const std::string& sub = "") {
    // A1: título limpo — sem retângulo translúcido atravessando o texto.
    // Só tipografia grande, subtítulo e linha fina de acento embaixo.
    if (sub.empty()) {
        drawTextFit(g_fontDisp800, title, 44, C_TEXT, cx, y + h / 2 - 4, w - 16, 1, 28);
    } else {
        drawTextFit(g_fontDisp800, title, 42, C_TEXT, cx, y + h / 2 - 14, w - 16, 1, 28);
        drawTextFit(g_fontUi700, sub, UiTheme::FONT_INSTRUCTION, C_TEXT2, cx, y + h / 2 + 20, w - 16, 1, 16);
    }
    int lineW = std::min(w - 140, 560);
    Color lc = accent; lc.a = 200;
    setColor(lc);
    SDL_Rect hair{cx - lineW / 2, y + h - 2, lineW, 2};
    SDL_RenderFillRect(g_ren, &hair);
}

// Switch LIGADO / DESLIGADO estilo Foto5
static inline void drawSwitchToggle(int x, int y, bool on, bool disabled = false) {
    Color bg = disabled ? hex(0x1E2530) : (on ? hex(0x14532D) : hex(0x1E2530));
    Color bd = disabled ? hex(0x334155) : (on ? C_GREEN : hex(0x475569));
    roundedRect(x, y, 134, 34, 17, bg, bd, 2);
    if (on && !disabled) {
        drawText(g_fontBodyBold, "LIGADO", 14, hex(0xDCFCE7), x + 48, y + 18, 1);
        fillCircle(x + 114, y + 17, 11, C_FOCUS);
    } else {
        fillCircle(x + 20, y + 17, 11, hex(0x64748B));
        drawText(g_fontBodyBold, "DESLIGADO", 13, C_MUTED, x + 80, y + 18, 1);
    }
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

// ---------- sprites e fundos reais (cache sob demanda + fallback seguro) ----------
static inline SDL_Texture* sprite(const std::string& name) {
    auto it = g_sprites.find(name);
    if (it != g_sprites.end()) return it->second;
    std::string path = g_romfsPrefix + "sprites/" + name + ".png";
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

static inline SDL_Texture* backgroundTex(const std::string& name) {
    auto it = g_backgrounds.find(name);
    if (it != g_backgrounds.end()) return it->second;
    std::string path = g_romfsPrefix + "backgrounds/" + name + ".png";
    int w = 0, h = 0, comp = 0;
    unsigned char* px = stbi_load(path.c_str(), &w, &h, &comp, 4);
    SDL_Texture* tex = nullptr;
    if (px && w > 0 && h > 0 && w <= 2048 && h <= 2048) {
        SDL_Surface* s = SDL_CreateRGBSurfaceFrom(px, w, h, 32, w * 4,
            0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
        tex = s ? SDL_CreateTextureFromSurface(g_ren, s) : nullptr;
        if (s) SDL_FreeSurface(s);
        stbi_image_free(px);
        if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    }
    g_backgrounds[name] = tex;
    return tex;
}

static inline void drawSprite(const std::string& name, int x, int y, int size) {
    SDL_Texture* t = sprite(name);
    if (!t) return;
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, 255);
    SDL_Rect dst{x, y, size, size};
    SDL_RenderCopy(g_ren, t, nullptr, &dst);
}

static inline void drawSpriteRect(const std::string& name, int x, int y, int w, int h) {
    SDL_Texture* t = sprite(name);
    if (!t || w <= 0 || h <= 0) return;
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, 255);
    SDL_Rect dst{x, y, w, h};
    SDL_RenderCopy(g_ren, t, nullptr, &dst);
}

static inline void drawSpriteCover(const std::string& name, int x, int y, int w, int h, Uint8 alpha = 255) {
    SDL_Texture* t = sprite(name);
    if (!t || w <= 0 || h <= 0) return;
    int tw = 0, th = 0;
    if (SDL_QueryTexture(t, nullptr, nullptr, &tw, &th) != 0 || tw <= 0 || th <= 0) return;
    double dstRatio = double(w) / double(h);
    double srcRatio = double(tw) / double(th);
    SDL_Rect src{0, 0, tw, th};
    if (srcRatio > dstRatio) {
        int cropW = std::max(1, int(std::round(double(th) * dstRatio)));
        src.x = (tw - cropW) / 2;
        src.w = cropW;
    } else if (srcRatio < dstRatio) {
        int cropH = std::max(1, int(std::round(double(tw) / dstRatio)));
        src.y = std::max(0, int((th - cropH) * 0.06)); // rosto no topo: banner nao corta a face
        src.h = cropH;
    }
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, alpha);
    SDL_Rect dst{x + g_shakeOx, y + g_shakeOy, w, h};
    SDL_RenderCopy(g_ren, t, &src, &dst);
    SDL_SetTextureAlphaMod(t, 255);
}

static inline void drawSpriteTinted(const std::string& name, int x, int y, int w, int h, Color tint, Uint8 alpha = 255) {
    SDL_Texture* t = sprite(name);
    if (!t || w <= 0 || h <= 0) return;
    SDL_SetTextureColorMod(t, tint.r, tint.g, tint.b);
    SDL_SetTextureAlphaMod(t, Uint8((int(tint.a) * int(alpha)) / 255));
    SDL_Rect dst{x + g_shakeOx, y + g_shakeOy, w, h};
    SDL_RenderCopy(g_ren, t, nullptr, &dst);
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, 255);
}

// Extrai 1 ou 2 iniciais maiúsculas (UTF-8 simples) para monograma neutro no avatar
static inline std::string agentInitials(const std::string& name) {
    auto nextChar = [](const std::string& s, size_t pos, size_t& len) -> std::string {
        if (pos >= s.size()) { len = 0; return ""; }
        unsigned char c = (unsigned char)s[pos];
        len = (c < 0x80) ? 1 : ((c & 0xE0) == 0xC0 ? 2 : ((c & 0xF0) == 0xE0 ? 3 : 4));
        if (pos + len > s.size()) len = s.size() - pos;
        std::string ch = s.substr(pos, len);
        if (len == 1 && ch[0] >= 'a' && ch[0] <= 'z') ch[0] = char(ch[0] - 32);
        return ch;
    };
    size_t i = 0;
    while (i < name.size() && name[i] == ' ') i++;
    if (i >= name.size()) return "?";
    size_t l1 = 0;
    std::string first = nextChar(name, i, l1);
    size_t sp = name.find(' ', i + l1);
    while (sp != std::string::npos && sp < name.size() && name[sp] == ' ') sp++;
    size_t l2 = 0;
    std::string second;
    if (sp != std::string::npos && sp < name.size()) second = nextChar(name, sp, l2);
    else if (i + l1 < name.size()) second = nextChar(name, i + l1, l2);
    return first + second;
}

// 0 = Neutro (silhueta + iniciais), 1 = Caracterizado (10 retratos monocromáticos de agentes)
static inline int g_avatarStyle = 1;

// Avatar v1.6: 100% neutro em cor de time (Neutro = silhueta+iniciais; Caracterizado = retrato monocromático)
// glaze opcional (a > 0) usado APENAS na tela secreta de revelação de papel (azul/vermelho)
static inline void drawAgentAvatarV16(int x, int y, int w, int h, const std::string& name,
                                      int seatNum = 0, Uint8 alpha = 255, bool goldTag = false,
                                      int avatarIdx = -1, Color glaze = {0, 0, 0, 0}) {
    if (w <= 0 || h <= 0 || !g_ren) return;
    if (g_avatarStyle == 1 && avatarIdx >= 0) {
        roundedRect(x, y, w, h, 10, hex(0x0F1724, alpha), hex(0x283548, alpha), 0);
        drawSpriteCover("portrait_" + std::to_string(avatarIdx % 10), x, y, w, h, alpha);
        if (glaze.a > 0) {
            setColor({glaze.r, glaze.g, glaze.b, Uint8((int(glaze.a) * int(alpha)) / 255)});
            SDL_Rect gr{x, y, w, h};
            SDL_RenderFillRect(g_ren, &gr);
        }
        // Vinheta sutil na base para não competir com o nome
        setColor({8, 13, 21, Uint8((110 * int(alpha)) / 255)});
        SDL_Rect vig{x, y + h - 30, w, 30};
        SDL_RenderFillRect(g_ren, &vig);
    } else {
        roundedRectGrad(x, y, w, h, 10, hex(0x1C2636), hex(0x0E1521), hex(0x283548), 0, alpha);
        if (glaze.a > 0) {
            setColor({glaze.r, glaze.g, glaze.b, Uint8((int(glaze.a) * int(alpha)) / 255)});
            SDL_Rect gr{x, y, w, h};
            SDL_RenderFillRect(g_ren, &gr);
        }
        drawSceneGrid(x + 2, y + 2, w - 4, h - 4, 24, hex(0x475A73, Uint8((34 * int(alpha)) / 255)));

        int icoSz = std::min(int(w * 0.72), int(h * 0.54));
        icoSz = std::max(40, std::min(112, icoSz));
        int ix = x + (w - icoSz) / 2;
        int iy = y + (h - icoSz) / 2 - 6;
        drawSpriteTinted("v16_agent", ix, iy, icoSz, icoSz, hex(0x9FB2C9), Uint8((165 * int(alpha)) / 255));

        std::string init = agentInitials(name);
        int pillW = std::min(w - 14, 52);
        int pillH = 24;
        int px = x + (w - pillW) / 2;
        int py = y + h - pillH - 10;
        roundedRect(px, py, pillW, pillH, 7, hex(0x0B121D, Uint8((230 * int(alpha)) / 255)),
                    hex(0x475A73, alpha), 1);
        drawText(g_fontDisp800, init, 18, hex(0xDCE6F2, alpha), px + pillW / 2, py + pillH / 2 + 1, 1);
    }

    if (seatNum > 0) {
        roundedRect(x + 8, y + 8, 40, 28, 7, {8, 13, 21, Uint8((224 * int(alpha)) / 255)},
                    goldTag ? C_AMBER : hex(0x5B718C, alpha), 1);
        drawText(g_fontUi800, "P" + std::to_string(seatNum), 16,
                 goldTag ? hex(0xF5D488, alpha) : hex(0xDCE6F2, alpha), x + 28, y + 23, 1);
    }

    setColor(hex(0x2B3A4F, alpha));
    SDL_Rect sep{x + w - 1, y + 2, 1, h - 4};
    SDL_RenderFillRect(g_ren, &sep);
}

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
            double dxC = (tx - 0.5) * 1.45, dyC = (ty - 0.45);
            double dC = sqrt(dxC * dxC + dyC * dyC);
            double spot = std::max(0.0, 1.0 - dC * 0.92);
            double vmul = 0.72 + 0.52 * spot;
            double r = C_BG.r * vmul, g = C_BG.g * vmul, b = C_BG.b * vmul + 3.0 * spot;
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
    for (auto& kv : g_backgrounds) if (kv.second) SDL_DestroyTexture(kv.second);
    g_backgrounds.clear();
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

// ---------- Rodapé fixo estilo Console Pro (SPEC 4.3 — y = 656..720) ----------
static inline Color tokenAccent(const std::string& tok) {
    if (tok == "A" || tok == "+") return C_GREEN;
    if (tok == "B") return C_SPY;
    if (tok == "X") return C_AMBER;
    if (tok == "Y") return C_FOCUS;
    if (tok == "L" || tok == "R" || tok == "L/R") return C_CMD;
    return C_TEXT;
}

static inline void drawButtonCross(int cx, int cy, char letter, int r = 15, Color accent = C_FOCUS) {
    fillCircle(cx, cy, r + 2, C_DARK);
    fillCircle(cx, cy, r, accent);
    drawText(g_fontBodyBold, std::string(1, letter), r + 5, C_DARK, cx, cy + 1, 1);
}

static inline void drawShoulderIcon(int cx, int cy, const std::string& label, Color accent = C_CMD) {
    int w = label.size() > 1 ? 52 : 34;
    roundedRect(cx - w / 2, cy - 13, w, 26, 8, accent, C_DARK, 1);
    drawText(g_fontBodyBold, label, 15, C_DARK, cx, cy + 1, 1);
}

static inline void drawDpadIcon(int cx, int cy, Color accent = C_TEXT) {
    roundedRect(cx - 5, cy - 13, 10, 26, 3, accent, accent, 0);
    roundedRect(cx - 13, cy - 5, 26, 10, 3, accent, accent, 0);
    fillCircle(cx, cy, 3, C_DARK);
}

static inline int measureGlyph(const std::string& tok) {
    auto plusPos = tok.find('+');
    if (plusPos != std::string::npos && plusPos > 0) {
        return measureGlyph(tok.substr(0, plusPos)) + 10 + measureGlyph(tok.substr(plusPos + 1));
    }
    if (tok == "D-Pad") return 26;
    if (tok == "A" || tok == "B" || tok == "X" || tok == "Y" || tok == "+" || tok == "-" || tok == "−") return 26;
    if (tok == "Segurar A") return 86;
    return std::max(44, textWidth(g_fontUi800, tok, 15) + 18);
}

static inline void drawGlyph(int x, int cy, const std::string& tok) {
    auto plusPos = tok.find('+');
    if (plusPos != std::string::npos && plusPos > 0) {
        std::string a = tok.substr(0, plusPos);
        std::string b = tok.substr(plusPos + 1);
        int wa = measureGlyph(a);
        drawGlyph(x, cy, a);
        drawText(g_fontUi800, "+", 15, C_MUTED, x + wa + 5, cy, 1);
        drawGlyph(x + wa + 10, cy, b);
        return;
    }
    if (tok == "D-Pad") {
        drawSprite("v16_dpad", x, cy - 13, 26);
        return;
    }
    if (tok == "A" || tok == "B" || tok == "X" || tok == "Y" || tok == "+" || tok == "-" || tok == "−") {
        bool prim = (tok == "A" || tok == "Y");
        fillCircle(x + 13, cy + 1, 13, {0, 0, 0, 140});
        fillCircle(x + 13, cy, 13, prim ? hex(0xFFFFFF) : hex(0x5B718C));
        fillCircle(x + 13, cy, 12, prim ? C_FOCUS : hex(0x1A2638));
        drawText(g_fontUi800, tok, 15, prim ? C_DARK : C_TEXT, x + 13, cy + 1, 1);
        return;
    }
    if (tok == "Segurar A") {
        drawGlyph(x, cy, "A");
        drawText(g_fontUi700, "segure", 16, C_FOCUS, x + 32, cy + 1);
        return;
    }
    int w = measureGlyph(tok);
    roundedRect(x, cy - 11, w, 24, 12, {0, 0, 0, 130}, {0, 0, 0, 0}, 0);
    roundedRect(x, cy - 12, w, 24, 12, hex(0x1A2638), hex(0x5B718C), 1);
    drawText(g_fontUi800, tok, 15, C_TEXT, x + w / 2, cy + 1, 1);
}

static inline int measureButtonPill(const std::string& tok, const std::string& label) {
    return measureGlyph(tok) + 8 + textWidth(g_fontUi700, label, UiTheme::FONT_FOOTER_LABEL);
}

static inline void drawButtonPill(int x, int y, const std::string& tok, const std::string& label,
                                  bool /*isPrimary*/ = false, double /*t*/ = 0.0) {
    int cy = y + UiTheme::FOOTER_H / 2;
    int gw = measureGlyph(tok);
    drawGlyph(x, cy, tok);
    drawText(g_fontUi700, label, UiTheme::FONT_FOOTER_LABEL, C_TEXT2, x + gw + 8, cy + 1);
}

static inline void drawFooter(const std::vector<std::pair<std::string, std::string>>& items,
                              int primaryIdx = -1, double t = 0.0) {
    int y = UiTheme::FOOTER_Y;
    setColor({7, 11, 18, 245});
    SDL_Rect bar{0, y, W, H - y};
    SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect line{0, y, W, 1};
    SDL_RenderFillRect(g_ren, &line);

    int totalW = 0;
    const int gap = UiTheme::FOOTER_ITEM_GAP;
    for (size_t i = 0; i < items.size(); i++) {
        totalW += measureButtonPill(items[i].first, items[i].second);
        if (i + 1 < items.size()) totalW += gap;
    }
    int x = (W - totalW) / 2;
    for (size_t i = 0; i < items.size(); i++) {
        drawButtonPill(x, y, items[i].first, items[i].second, int(i) == primaryIdx, t);
        x += measureButtonPill(items[i].first, items[i].second) + gap;
    }
}

// Pílula oval R1..R5 (HUD 68x30 ou rodapé do card horizontal 54x27 / 46x25 / 38x24)
// state: 0=future/off, 1=ok(azul+check), 2=fail(vermelho+x), 3=cur(contorno claro+clock), 4=offcur
static inline void drawRoundPillV16(int x, int y, int w, int h, int roundNum, int st, bool compact = false) {
    Color bg = hex(0x0D1522, 220), bd = hex(0x2B3A4F), tx = C_MUTED;
    const char* ico = nullptr;
    Color icoCol = tx;
    if (st == 1) { bg = hex(0x0E3A66); bd = C_RES; tx = hex(0xBFE3FF); ico = "v16_check"; icoCol = hex(0x7FE3FF); }
    else if (st == 2) { bg = hex(0x4A121B); bd = C_SPY; tx = hex(0xFFC2C8); ico = "v16_x"; icoCol = hex(0xFF9AA3); }
    else if (st == 3) { bg = hex(0x16283E); bd = C_FOCUS; tx = C_FOCUS; ico = "v16_clock"; icoCol = C_FOCUS; }
    else if (st == 4) { bg = hex(0x101A28); bd = hex(0x5B718C); tx = C_TEXT2; ico = "v16_clock"; icoCol = C_MUTED; }
    roundedRect(x, y, w, h, h / 2, bg, bd, st == 3 ? 2 : 1);
    std::string lbl = "R" + std::to_string(roundNum);
    int fontPx = compact ? (w < 42 ? 13 : 15) : 16;
    int icoSz = compact ? (w < 42 ? 12 : 14) : 16;
    if (ico) {
        int tw = textWidth(g_fontUi800, lbl, fontPx);
        int tot = tw + 4 + icoSz;
        int sx = x + (w - tot) / 2;
        drawText(g_fontUi800, lbl, fontPx, tx, sx, y + h / 2 + 1, 0);
        drawSpriteTinted(ico, sx + tw + 3, y + (h - icoSz) / 2, icoSz, icoSz, icoCol);
    } else {
        drawText(g_fontUi800, lbl, fontPx, tx, x + w / 2, y + h / 2 + 1, 1);
    }
}

// HUD superior compacto v1.6 (Placar Azul x Vermelho + pílulas ovais R1..R5 + Rejeições)
static inline void drawHudV16(int resScore, int spyScore, const int roundStates[5], int rejections) {
    setColor({8, 12, 19, 240});
    SDL_Rect bar{0, 0, W, 86}; SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect ln{0, 85, W, 1}; SDL_RenderFillRect(g_ren, &ln);

    // Placar à esquerda
    roundedRect(48, 22, 134, 42, 10, hex(0x0E2A47), C_RES, 1);
    drawText(g_fontUi800, "AZUL", 15, C_CMD, 64, 44, 0);
    drawText(g_fontDisp800, std::to_string(resScore), 30, C_TEXT, 158, 44, 2);

    drawText(g_fontDisp800, "×", 24, C_MUTED, 196, 44, 1);

    roundedRect(210, 22, 144, 42, 10, hex(0x3D141D), C_SPY, 1);
    drawText(g_fontUi800, "ESPIÕES", 15, hex(0xFF9AA3), 226, 44, 0);
    drawText(g_fontDisp800, std::to_string(spyScore), 30, C_TEXT, 338, 44, 2);

    // Pílulas ovais R1..R5 no centro
    int pw = 66, ph = 30, pgap = 10;
    int totW = 5 * pw + 4 * pgap;
    int px0 = (W - totW) / 2;
    for (int i = 0; i < 5; i++) {
        drawRoundPillV16(px0 + i * (pw + pgap), 28, pw, ph, i + 1, roundStates[i], false);
    }

    // Rejeições à direita (L3: bolinhas maiores + "1 de 5")
    int rx = W - 48 - 252;
    roundedRect(rx, 20, 252, 46, 10, hex(0x131D2D), rejections >= 4 ? C_AMBER : C_BORDER, 1);
    drawText(g_fontUi800, "REJEIÇÕES", 15, rejections >= 4 ? hex(0xFBE3A1) : C_MUTED, rx + 14, 44, 0);
    for (int i = 0; i < 5; i++) {
        Color dc = (i < rejections) ? (rejections >= 4 ? C_SPY : C_AMBER) : hex(0x2B3A4F);
        fillCircle(rx + 118 + i * 18, 43, 7, dc);
    }
    drawText(g_fontUi800, std::to_string(rejections) + " de 5", 15, C_TEXT2, rx + 238, 44, 2);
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

// Fundo pré-renderizado v1.6: bg_warroom_v16 (padrão) e bg_redalert_v16 (mood 3 = Tiro Final / Vitória Espiões)
static inline void drawBackdrop(double /*t*/ = 0.0, int mood = 0, bool useThemeBg = false) {
    SDL_Texture* bg = nullptr;
    if (!useThemeBg) {
        bg = backgroundTex(mood == 3 ? "bg_redalert_v16" : "bg_warroom_v16");
    }
    if (bg) {
        SDL_Rect dst{0, 0, W, H};
        SDL_RenderCopy(g_ren, bg, nullptr, &dst);
    } else {
        rebuildBgTex();
        if (g_bgTex) {
            SDL_Rect dst{0, 0, W, H};
            SDL_RenderCopy(g_ren, g_bgTex, nullptr, &dst);
        } else {
            setColor(C_BG); SDL_RenderClear(g_ren);
        }
    }
}

static inline void drawPanelShell(const std::string& title, const std::string& sub, const char* version) {
    // Barra superior metálica estilo Foto5 / Foto6
    setColor({15, 20, 28, 240});
    SDL_Rect topBar{0, 0, W, 62};
    SDL_RenderFillRect(g_ren, &topBar);
    setColor(C_BORDER);
    SDL_Rect bLine{0, 62, W, 2};
    SDL_RenderFillRect(g_ren, &bLine);
    drawText(g_fontDisplay, title, 28, C_TEXT, 56, 32);
    if (!sub.empty()) drawText(g_fontBody, sub, 18, C_MUTED, 56, 84);
    std::string meta = currentClockHHMM() + "   •   v" + std::string(version);
    drawText(g_fontBodyBold, meta, 18, C_TEXT2, 1232, 32, 2);
}

static inline void drawScreenFade(double age) {
    const double dur = 0.20;
    if (age < 0.0 || age >= dur) return;
    double k = 1.0 - (age / dur);
    setColor({8, 10, 14, Uint8(k * 155)});
    SDL_Rect full{0, 0, W, H};
    SDL_RenderFillRect(g_ren, &full);
}
