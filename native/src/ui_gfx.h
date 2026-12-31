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
#include <string_view>
#include <utility>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "ui_theme.h"
#include "content.h"
#include "ui_scale.h"

static const int W = UiTheme::SCREEN_W, H = UiTheme::SCREEN_H;

static std::string g_romfsPrefix = "romfs:/";

// ---------- Paleta & Tokens Visuais exatos do :root (v1.6 — definidos em ui_theme.h) ----------
static Color C_BG = hex(UiTheme::HEX_BG), C_CARD = hex(UiTheme::HEX_CARD), C_CARD_TOP = hex(UiTheme::HEX_CARD_TOP),
    C_CARD_FOCUS = hex(UiTheme::HEX_CARD_TOP), C_BORDER = hex(UiTheme::HEX_BORDER), C_FOCUS = hex(UiTheme::HEX_FOCUS),
    C_HEADER = hex(UiTheme::HEX_HEADER), C_TAB = hex(UiTheme::HEX_CARD), C_PANEL = hex(UiTheme::HEX_PANEL), C_LINE = hex(UiTheme::HEX_BORDER);
static Color C_RES = hex(UiTheme::HEX_RES), C_ACCENT = hex(UiTheme::HEX_ACCENT),
    C_SPY = hex(UiTheme::HEX_SPY), C_GREEN = hex(UiTheme::HEX_GREEN), C_AMBER = hex(UiTheme::HEX_AMBER);
static const Color C_RES_DEEP = hex(UiTheme::HEX_RES_DEEP), C_CMD = hex(UiTheme::HEX_CMD),
    C_SPY_DEEP = hex(UiTheme::HEX_SPY_DEEP),
    C_TEXT = hex(UiTheme::HEX_TEXT), C_TEXT2 = hex(UiTheme::HEX_TEXT2), C_MUTED = hex(UiTheme::HEX_MUTED),
    C_DARK = hex(UiTheme::HEX_DARK);
// v0.14.0: cores principais vêm do conteúdo editável (conteudo.json).
static inline void applyContentColors() {
    C_RES = hex(g_content.corResistencia); C_SPY = hex(g_content.corEspioes);
    C_GREEN = hex(g_content.corVerde); C_AMBER = hex(g_content.corAmbar);
    C_ACCENT = hex(g_content.corDestaque); C_FOCUS = hex(g_content.corFoco);
}

static const char* kThemeNames[4] = {
    "Sala de Guerra (v1.6)", "OLED Clássico", "Ano Novo Dourado", "Natal Festivo"
};
static const Color C_AVATAR[10] = {
    hex(UiTheme::HEX_AZUL_CLARO_3B82F6), hex(UiTheme::HEX_CIANO_MEDIO_10B981), hex(UiTheme::HEX_LARANJA_MEDIO_F59E0B), hex(UiTheme::HEX_ROSA_CLARO_EC4899), hex(UiTheme::HEX_AZUL_CLARO_8B5CF6),
    hex(UiTheme::HEX_AZUL_MEDIO_06B6D4), hex(UiTheme::HEX_LARANJA_MEDIO_F97316), hex(UiTheme::HEX_VERDE_MEDIO_84CC16), hex(UiTheme::HEX_VERMELHO_CLARO_EF4444), hex(UiTheme::HEX_CIANO_MEDIO_14B8A6),
};

static inline void applyTheme(int idx) {
    if (idx == 1) { // OLED Clássico
        C_BG = hex(UiTheme::HEX_AZUL_FUNDO_060911); C_PANEL = hex(UiTheme::HEX_AZUL_FUNDO_0C1424); C_HEADER = hex(UiTheme::HEX_AZUL_FUNDO_0B1221);
        C_CARD = hex(UiTheme::HEX_AZUL_FUNDO_111A2B); C_CARD_TOP = hex(UiTheme::HEX_AZUL_ESCURO_18253D); C_CARD_FOCUS = hex(UiTheme::HEX_AZUL_ESCURO_192A47);
        C_BORDER = hex(UiTheme::HEX_AZUL_ESCURO_334766); C_LINE = hex(UiTheme::HEX_AZUL_ESCURO_1E2D47); C_TAB = hex(UiTheme::HEX_AZUL_ESCURO_1A253A); C_FOCUS = hex(UiTheme::HEX_FOCUS);
    } else if (idx == 2) { // Ano Novo Dourado
        C_BG = hex(UiTheme::HEX_AZUL_FUNDO_0B0A10); C_PANEL = hex(UiTheme::HEX_AZUL_FUNDO_161320); C_HEADER = hex(UiTheme::HEX_AZUL_FUNDO_12101B);
        C_CARD = hex(UiTheme::HEX_AZUL_FUNDO_1E1A2A); C_CARD_TOP = hex(UiTheme::HEX_AZUL_ESCURO_282236); C_CARD_FOCUS = hex(UiTheme::HEX_ROXO_ESCURO_31273D);
        C_BORDER = hex(UiTheme::HEX_LARANJA_ESCURO_634C2C); C_LINE = hex(UiTheme::HEX_LARANJA_ESCURO_413322); C_TAB = hex(UiTheme::HEX_ROXO_FUNDO_251E30); C_FOCUS = hex(UiTheme::HEX_FOCUS);
    } else if (idx == 3) { // Natal Festivo
        C_BG = hex(UiTheme::HEX_VERDE_FUNDO_08100B); C_PANEL = hex(UiTheme::HEX_VERDE_FUNDO_101F17); C_HEADER = hex(UiTheme::HEX_VERDE_FUNDO_0C1811);
        C_CARD = hex(UiTheme::HEX_VERDE_FUNDO_162B20); C_CARD_TOP = hex(UiTheme::HEX_VERDE_ESCURO_1E3A2C); C_CARD_FOCUS = hex(UiTheme::HEX_VERDE_ESCURO_234433);
        C_BORDER = hex(UiTheme::HEX_VERDE_ESCURO_34634A); C_LINE = hex(UiTheme::HEX_VERDE_ESCURO_274B38); C_TAB = hex(UiTheme::HEX_VERDE_FUNDO_1A3326); C_FOCUS = hex(UiTheme::HEX_FOCUS);
    } else { // 0: Sala de Guerra (v1.6) — tokens exatos do :root
        C_BG = hex(UiTheme::HEX_BG); C_PANEL = hex(UiTheme::HEX_PANEL); C_HEADER = hex(UiTheme::HEX_AZUL_FUNDO_080C13);
        C_CARD = hex(UiTheme::HEX_CARD); C_CARD_TOP = hex(UiTheme::HEX_AZUL_ESCURO_1C2C46); C_CARD_FOCUS = hex(UiTheme::HEX_AZUL_ESCURO_1C2C46);
        C_BORDER = hex(UiTheme::HEX_BORDER); C_LINE = hex(UiTheme::HEX_BORDER); C_TAB = hex(UiTheme::HEX_CARD); C_FOCUS = hex(UiTheme::HEX_FOCUS);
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
static int g_shakeOx = 0, g_shakeOy = 0; // tremida de tela (unidades de design)

struct TextTex { SDL_Texture* tex; int w, h; unsigned lastUse = 0; int texW = 0, texH = 0; };
// std::less<> (transparente) permite buscar por std::string_view sem
// construir std::string a cada desenho (v0.10.0, desempenho).
static std::map<std::string, TextTex, std::less<>> g_textCache;
struct SpriteTex { SDL_Texture* tex; int w, h; };
static std::map<std::string, SpriteTex, std::less<>> g_sprites;
static std::map<std::string, SDL_Texture*, std::less<>> g_backgrounds;
static unsigned g_uiFrame = 0; // avanca 1x/frame em drawBackdrop (idade do cache de texto)
static SDL_Texture* g_circleTex = nullptr;
static SDL_Texture* g_ringTex = nullptr;
static SDL_Texture* g_alphaGradTex = nullptr; // degrade vertical 1x256 (GPU interpola: liso em qualquer resolucao)
static SDL_Texture* g_bgTex = nullptr;
static Uint32 g_bgColorKey = 0;

static inline void ensurePrimitives() {
    if (!g_ren) return;
    if (!g_circleTex) {
        const int sz = 384; // v0.12.0: primitiva grande p/ circulo/canto nitido em 1080p
        const double c = (sz - 1) * 0.5, rad = sz * 0.5 - 6.0;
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
        const int sz = 384;
        const double c = (sz - 1) * 0.5, rOut = sz * 0.5 - 6.0, rIn = rOut - 22.5;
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
    if (!g_alphaGradTex) {
        // Alfa quadratico 0->245 (mesma curva das faixas antigas de 4px,
        // mas interpolado pela GPU: sem degrau em 720p nem em 1080p).
        const int gh = 256;
        std::vector<Uint32> px(gh, 0);
        for (int y = 0; y < gh; y++) {
            double k = double(y) / double(gh - 1);
            px[y] = (Uint32(Uint8(k * k * 245.0)) << 24) | 0x00FFFFFFu;
        }
        SDL_Surface* s = SDL_CreateRGBSurfaceFrom(px.data(), 1, gh, 32, 4,
            0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        if (s) {
            g_alphaGradTex = SDL_CreateTextureFromSurface(g_ren, s);
            SDL_FreeSurface(s);
            if (g_alphaGradTex) SDL_SetTextureBlendMode(g_alphaGradTex, SDL_BLENDMODE_BLEND);
        }
    }
}

// Degrade vertical transparente->cor (base da foto atras do nome etc.).
static inline void drawVerticalAlphaGradient(int x, int y, int w, int h, Color c) {
    if (!g_ren || w <= 0 || h <= 0) return;
    ensurePrimitives();
    if (!g_alphaGradTex) { // fallback: faixas finas
        for (int gy = 0; gy < h; gy += 2) {
            float k = float(gy) / float(h);
            SDL_SetRenderDrawColor(g_ren, c.r, c.g, c.b, Uint8(k * k * float(c.a)));
            SDL_Rect st{x, y + gy, w, 2};
            SDL_RenderFillRect(g_ren, &st);
        }
        return;
    }
    SDL_SetTextureColorMod(g_alphaGradTex, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(g_alphaGradTex, c.a);
    SDL_Rect dst{x + g_shakeOx, y + g_shakeOy, w, h};
    SDL_RenderCopy(g_ren, g_alphaGradTex, nullptr, &dst);
    SDL_SetTextureAlphaMod(g_alphaGradTex, 255);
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

// Medida exata do texto SEM alocar memoria: decodifica UTF-8 no ato
// (antes: um std::vector por chamada, varias vezes por frame em
// fitFontPx/drawWrapped/rodape). Resultado identico ao anterior.
static inline int textWidthRaw(Font& font, const std::string& text, int px) {
    if (!font.ok || text.empty()) return 0;
    float scale = stbtt_ScaleForPixelHeight(&font.info, float(px));
    int width = 0;
    int prevCp = -1;
    for (size_t i = 0; i < text.size();) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        unsigned int cp;
        if (c < 0x80) { cp = c; i += 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < text.size()) { cp = ((c & 0x1F) << 6) | (text[i+1] & 0x3F); i += 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < text.size()) { cp = ((c & 0x0F) << 12) | ((text[i+1] & 0x3F) << 6) | (text[i+2] & 0x3F); i += 3; }
        else { cp = '?'; i += 1; }
        if (prevCp >= 0)
            width += int(stbtt_GetCodepointKernAdvance(&font.info, prevCp, int(cp)) * scale);
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&font.info, int(cp), &adv, &lsb);
        width += int(adv * scale);
        prevCp = int(cp);
    }
    return width + 4;
}

// Cache de larguras: medir o mesmo texto/fonte/tamanho de novo (rodape,
// fitFontPx dos nomes, placar — dezenas de vezes por frame) vira uma busca
// em mapa em vez de varrer glifo a glifo na fonte. Valor exato (o mesmo de
// textWidthRaw); fontes sao carregadas 1x e nunca trocam, entao nao expira.
// Teto com descarte parcial (so inteiros, sem textura p/ destruir).
static std::map<std::string, int, std::less<>> g_widthCache;
static inline int textWidth(Font& font, const std::string& text, int px) {
    if (!font.ok || text.empty()) return 0;
    char keybuf[640];
    int klen = snprintf(keybuf, sizeof(keybuf), "%d|%p|%s", px,
                        (const void*)&font, text.c_str());
    if (klen < 0 || klen >= int(sizeof(keybuf))) return textWidthRaw(font, text, px);
    std::string_view key(keybuf, size_t(klen));
    auto it = g_widthCache.find(key);
    if (it != g_widthCache.end()) return it->second;
    int w = textWidthRaw(font, text, px);
    if (g_widthCache.size() > 2048) { // descarta metade (ordem do mapa)
        auto mid = g_widthCache.begin();
        std::advance(mid, g_widthCache.size() / 2);
        g_widthCache.erase(g_widthCache.begin(), mid);
    }
    g_widthCache[std::string(key)] = w;
    return w;
}

// Escala de saida: 1.0 portatil (1280x720), 1.5 dock/TV (1920x1080).
// Definida em main.cpp a partir do tamanho REAL de saida do renderer;
// fontes/degrade/fundo procedural nascem ja nessa resolucao (v0.12.0,
// docs/RESOLUCAO.md). O palco logico continua 1280x720 unidades.
static float g_renderScale = 1.0f;

static inline void clearTextCache() {
    for (auto& kv : g_textCache) if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    g_textCache.clear();
}
// Cache cheio: descarta primeiro o que nao e desenhado ha ~15s; se ainda
// passar do teto, descarta os mais antigos ate voltar a 600. Antes o cache
// inteiro (750 texturas) era destruido de uma vez e tudo era re-renderizado
// nos frames seguintes (travadinha periodica, ex.: relogio/contagem).
static inline void evictTextCache() {
    for (auto it = g_textCache.begin(); it != g_textCache.end();) {
        if (g_uiFrame - it->second.lastUse > 900) {
            if (it->second.tex) SDL_DestroyTexture(it->second.tex);
            it = g_textCache.erase(it);
        } else ++it;
    }
    while (g_textCache.size() > 600) {
        auto oldest = g_textCache.begin();
        for (auto it = g_textCache.begin(); it != g_textCache.end(); ++it)
            if (it->second.lastUse < oldest->second.lastUse) oldest = it;
        if (oldest->second.tex) SDL_DestroyTexture(oldest->second.tex);
        g_textCache.erase(oldest);
    }
}

static inline TextTex renderText(Font& font, const std::string& text, int px, Color col) {
    if (!font.ok || !g_ren || text.empty()) return {nullptr, 0, 0};
    float fs = std::max(0.5f, std::min(2.0f, g_renderScale));
    int rpx = UiScale::fontRasterPx(px, fs);
    // Chave montada em buffer de pilha e buscada por string_view: zero
    // alocacao no caminho comum (texto ja em cache, o caso de quase todo
    // drawText). A std::string da chave so nasce ao inserir texto novo.
    char keybuf[640];
    int klen = snprintf(keybuf, sizeof(keybuf), "%d|%p|%d|%s", rpx,
                        (const void*)&font,
                        (col.r << 16) | (col.g << 8) | col.b, text.c_str());
    std::string keyStorage;
    std::string_view keyView;
    if (klen >= 0 && klen < int(sizeof(keybuf))) {
        keyView = std::string_view(keybuf, size_t(klen));
    } else { // texto gigante: caminho antigo, sem truncar a chave
        keyStorage = std::to_string(rpx) + "|" + std::to_string((col.r << 16) | (col.g << 8) | col.b) + "|" + text;
        keyView = keyStorage;
    }
    auto it = g_textCache.find(keyView);
    if (it != g_textCache.end()) { it->second.lastUse = g_uiFrame; return it->second; }
    if (g_textCache.size() > 750) evictTextCache();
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
    TextTex tt{tex, int(round(width / fs)), int(round(height / fs)), g_uiFrame, width, height};
    g_textCache[std::string(keyView)] = tt;
    return tt;
}

static inline void drawText(Font& font, const std::string& text, int px, Color col, int x, int y, int align = 0) {
    if (text.empty()) return;
    TextTex tt = renderText(font, text, px, col);
    if (!tt.tex) return;
    SDL_SetTextureAlphaMod(tt.tex, col.a);
    // Retangulo float exato (v0.12.0): a textura ja nasceu no tamanho de
    // saida; desenhar com largura fracionaria exata faz 1 texel = 1 pixel
    // na TV, sem o reamostragem do arredondamento inteiro antigo.
    float fs = std::max(0.5f, std::min(2.0f, g_renderScale));
    float dw = tt.texW > 0 ? UiScale::designSizeOf(tt.texW, fs) : float(tt.w);
    float dh = tt.texH > 0 ? UiScale::designSizeOf(tt.texH, fs) : float(tt.h);
    float dx = align == 1 ? float(x) - dw * 0.5f : align == 2 ? float(x) - dw : float(x);
    SDL_FRect dst{dx, float(y) - dh * 0.5f, dw, dh};
    SDL_RenderCopyF(g_ren, tt.tex, nullptr, &dst);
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
// Texto com degradê vertical (identidade visual Figma v0.16.0: nomes metálicos #FFFFFF -> #888888).
// Mesmo cache g_textCache: zero alocação por frame e mesma nitidez nativa 720p/1080p.
static inline TextTex renderTextGrad(Font& font, const std::string& text, int px,
                                     Color topCol, Color botCol) {
    if (!font.ok || !g_ren || text.empty()) return {nullptr, 0, 0};
    float fs = std::max(0.5f, std::min(2.0f, g_renderScale));
    int rpx = UiScale::fontRasterPx(px, fs);
    unsigned tRGB = (unsigned(topCol.r) << 16) | (unsigned(topCol.g) << 8) | topCol.b;
    unsigned bRGB = (unsigned(botCol.r) << 16) | (unsigned(botCol.g) << 8) | botCol.b;
    char keybuf[640];
    int klen = snprintf(keybuf, sizeof(keybuf), "G|%d|%p|%06X|%06X|%s", rpx,
                        (const void*)&font, tRGB, bRGB, text.c_str());
    std::string keyStorage;
    std::string_view keyView;
    if (klen >= 0 && klen < int(sizeof(keybuf))) {
        keyView = std::string_view(keybuf, size_t(klen));
    } else {
        keyStorage = "G|" + std::to_string(rpx) + "|" + std::to_string(tRGB) + "|" + std::to_string(bRGB) + "|" + text;
        keyView = keyStorage;
    }
    auto it = g_textCache.find(keyView);
    if (it != g_textCache.end()) { it->second.lastUse = g_uiFrame; return it->second; }
    if (g_textCache.size() > 750) evictTextCache();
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
    int capTop = std::max(0, baseline - int(ascent * scale * 0.78f));
    int capSpan = std::max(1, baseline - capTop);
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
                    double f = std::max(0.0, std::min(1.0, double(dy - capTop) / double(capSpan)));
                    Uint8 cr = Uint8(topCol.r + (botCol.r - topCol.r) * f);
                    Uint8 cg = Uint8(topCol.g + (botCol.g - topCol.g) * f);
                    Uint8 cb = Uint8(topCol.b + (botCol.b - topCol.b) * f);
                    dst = (Uint32(na) << 24) | (Uint32(cr) << 16) | (Uint32(cg) << 8) | cb;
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
    TextTex tt{tex, int(round(width / fs)), int(round(height / fs)), g_uiFrame, width, height};
    g_textCache[std::string(keyView)] = tt;
    return tt;
}

static inline void drawTextGrad(Font& font, const std::string& text, int px,
                                Color topCol, Color botCol, int x, int y,
                                int align = 0, Uint8 alpha = 255) {
    if (text.empty()) return;
    TextTex tt = renderTextGrad(font, text, px, topCol, botCol);
    if (!tt.tex) return;
    SDL_SetTextureAlphaMod(tt.tex, alpha);
    float fs = std::max(0.5f, std::min(2.0f, g_renderScale));
    float dw = tt.texW > 0 ? UiScale::designSizeOf(tt.texW, fs) : float(tt.w);
    float dh = tt.texH > 0 ? UiScale::designSizeOf(tt.texH, fs) : float(tt.h);
    float dx = align == 1 ? float(x) - dw * 0.5f : align == 2 ? float(x) - dw : float(x);
    SDL_FRect dst{dx, float(y) - dh * 0.5f, dw, dh};
    SDL_RenderCopyF(g_ren, tt.tex, nullptr, &dst);
}

// Nome do jogador: protagonista do card (>= FONT_NAME_MIN sempre que couber).
// Identidade visual Figma v0.16.0: degradê metálico vertical (#FFFFFF -> #888888)
// com sombra sutil para leitura a 3m da TV quando a cor é clara.
static inline void drawPlayerName(const std::string& name, int startPx, Color col,
                                  int x, int y, int maxW, int align = 0) {
    int px = fitFontPx(g_fontDisp800, name, std::max(startPx, UiTheme::FONT_NAME_MIN), maxW, 16);
    if (col.r >= 220 && col.g >= 220 && col.b >= 220) {
        drawText(g_fontDisp800, name, px, {0, 0, 0, Uint8((165 * int(col.a)) / 255)}, x, y + 2, align);
        drawTextGrad(g_fontDisp800, name, px, hex(0xFFFFFF),
                     hex(UiTheme::HEX_ID_NOME_CINZA), x, y, align, col.a);
    } else {
        drawText(g_fontDisp800, name, px, col, x, y, align);
    }
}

// ---------- formas anti-aliased via GPU (zero serrilhado!) ----------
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
        SDL_Rect sTL{0, 0, 192, 192}, dTL{rx, ry, r, r};
        SDL_Rect sTR{192, 0, 192, 192}, dTR{rx + w - r, ry, r, r};
        SDL_Rect sBL{0, 192, 192, 192}, dBL{rx, ry + h - r, r, r};
        SDL_Rect sBR{192, 192, 192, 192}, dBR{rx + w - r, ry + h - r, r, r};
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
    SDL_Rect rs[8] = {
        {rx, ry, len, thick}, {rx, ry, thick, len},
        {rx + w - len, ry, len, thick}, {rx + w - thick, ry, thick, len},
        {rx, ry + h - thick, len, thick}, {rx, ry + h - len, thick, len},
        {rx + w - len, ry + h - thick, len, thick}, {rx + w - thick, ry + h - len, thick, len},
    };
    SDL_RenderFillRects(g_ren, rs, 8); // mesmos pixels, 1 chamada (antes: 8)
}


// Retângulo arredondado com degradê linear vertical (2 cores) + borda nítida (100% compatível SDL2)
// v0.13.0: ui_anim (transição/intersticial) desenha ícone tingido; declaração
// antecipada porque a definição fica mais abaixo, junto dos sprites.
static inline void drawSpriteTinted(const std::string& name, int x, int y, int w, int h,
                                    Color tint, Uint8 alpha);
#include "ui_anim.h"

static inline void roundedRectGrad(int x, int y, int w, int h, int r, Color topCol, Color botCol,
                                   Color border, int borderW = 2, Uint8 alpha = 255) {
    if (w <= 0 || h <= 0 || !g_ren) return;
    if (borderW > 0) {
        Color bd = border; bd.a = Uint8((int(border.a) * int(alpha)) / 255);
        roundedRect(x - borderW, y - borderW, w + 2 * borderW, h + 2 * borderW, r + borderW, bd, bd, 0);
    }
    r = std::min(r, std::min(w / 2, h / 2));
    int rx = x + g_shakeOx, ry = y + g_shakeOy;
    // Desempenho (v0.10.0): antes era 1 SDL_RenderFillRect por linha do card
    // (centenas por card, milhares por frame na grade de jogadores). Linhas
    // consecutivas com a MESMA cor final vao juntas num SDL_RenderFillRects:
    // os pixels sao exatamente os mesmos, so cai o numero de chamadas.
    // v0.12.0: na dock o degrade e subdividido (passos de ~1px do
    // aparelho, retangulos float) p/ nascer em 1080p; no portatil
    // sub=1 e o desenho e identico ao de antes.
    const int sub = UiScale::gradientSubSteps(g_renderScale);
    const float rowH = 1.0f / float(sub);
    static std::vector<SDL_FRect> batch;
    batch.clear();
    Color batchCol{0, 0, 0, 0};
    bool batchOpen = false;
    auto flushBatch = [&]() {
        if (batchOpen && !batch.empty()) {
            setColor(batchCol);
            SDL_RenderFillRectsF(g_ren, batch.data(), int(batch.size()));
            batch.clear();
        }
        batchOpen = false;
    };
    for (int row = 0; row < h * sub; row++) {
        const double rowY = double(row) / double(sub); // topo em unidades
        int inset = 0;
        if (r > 0) {
            if (rowY < r) {
                double dy = double(r) - (rowY + 0.5 / sub);
                inset = int(ceil(double(r) - sqrt(std::max(0.0, double(r * r) - dy * dy))));
            } else if (rowY >= h - r) {
                double dy = (rowY + 0.5 / sub) - double(h - r);
                inset = int(ceil(double(r) - sqrt(std::max(0.0, double(r * r) - dy * dy))));
            }
        }
        double f = (h > 1) ? std::min(1.0, rowY / double(h - 1)) : 0.0;
        Color c{
            Uint8(topCol.r + (botCol.r - topCol.r) * f),
            Uint8(topCol.g + (botCol.g - topCol.g) * f),
            Uint8(topCol.b + (botCol.b - topCol.b) * f),
            Uint8((int(topCol.a + (botCol.a - topCol.a) * f) * int(alpha)) / 255)
        };
        int lineW = std::max(0, w - 2 * inset);
        if (lineW <= 0) continue;
        if (!batchOpen || c.r != batchCol.r || c.g != batchCol.g ||
            c.b != batchCol.b || c.a != batchCol.a) {
            flushBatch();
            batchCol = c;
            batchOpen = true;
        }
        batch.push_back(SDL_FRect{float(rx + inset), float(ry) + float(rowY), float(lineW), rowH});
    }
    flushBatch();
}

// Grade tática interna 32px para artes dos cards (Home / Setup)
static inline void drawSceneGrid(int x, int y, int w, int h, int step = 32, Color c = hex(UiTheme::HEX_AZUL_MEDIO_3A506E, 56)) {
    if (!g_ren || w <= 0 || h <= 0) return;
    int rx = x + g_shakeOx, ry = y + g_shakeOy;
    setColor(c);
    static std::vector<SDL_Rect> lines; // reutilizado, sem alocacao por frame
    lines.clear();
    for (int gx = step; gx < w; gx += step) lines.push_back(SDL_Rect{rx + gx, ry, 1, h});
    for (int gy = step; gy < h; gy += step) lines.push_back(SDL_Rect{rx, ry + gy, w, 1});
    if (!lines.empty()) SDL_RenderFillRects(g_ren, lines.data(), int(lines.size()));
}

// Rebites metálicos sutis nos 4 cantos de painéis AAA (Foto1 / Foto5)
static inline void drawMetalRivets(int x, int y, int w, int h) {
    Color rv = hex(UiTheme::HEX_AZUL_MEDIO_64748B, 170);
    fillCircle(x + 11, y + 11, 3, rv);
    fillCircle(x + w - 11, y + 11, 3, rv);
    fillCircle(x + 11, y + h - 11, 3, rv);
    fillCircle(x + w - 11, y + h - 11, 3, rv);
}

// Placa militar Dog Tag pendurada no card (Foto2 / Foto8)
#include "ui_banner.h"

// Cabeçalho aberto de alto impacto (sem caixote pesado — brilho sutil + tipografia grande + linha fina)

// Switch LIGADO / DESLIGADO estilo Foto5

// ---------- sprites e fundos reais (cache sob demanda + fallback seguro) ----------
static inline SpriteTex spriteEntry(const std::string& name) {
    auto it = g_sprites.find(std::string_view(name));
    if (it != g_sprites.end()) return it->second;
    std::string path = g_romfsPrefix + "sprites/" + name + ".png";
    int w = 0, h = 0, comp = 0;
    unsigned char* px = stbi_load(path.c_str(), &w, &h, &comp, 4);
    SDL_Texture* tex = nullptr;
    if (px && w > 0 && h > 0 && w <= 1024 && h <= 1024) {
        SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(px, w, h, 32, w * 4,
            0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
        tex = surf ? SDL_CreateTextureFromSurface(g_ren, surf) : nullptr;
        if (surf) SDL_FreeSurface(surf);
        if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    }
    if (px) stbi_image_free(px);
    SpriteTex entry{tex, tex ? w : 0, tex ? h : 0};
    g_sprites[name] = entry;
    return entry;
}
static inline SDL_Texture* sprite(const std::string& name) { return spriteEntry(name).tex; }

static inline SDL_Texture* backgroundTex(const std::string& name) {
    auto it = g_backgrounds.find(std::string_view(name));
    if (it != g_backgrounds.end()) return it->second;
    std::string path = g_romfsPrefix + "backgrounds/" + name + ".png";
    int w = 0, h = 0, comp = 0;
    unsigned char* px = stbi_load(path.c_str(), &w, &h, &comp, 4);
    SDL_Texture* tex = nullptr;
    if (px && w > 0 && h > 0 && w <= 2048 && h <= 2048) {
        SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(px, w, h, 32, w * 4,
            0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
        tex = surf ? SDL_CreateTextureFromSurface(g_ren, surf) : nullptr;
        if (surf) SDL_FreeSurface(surf);
        if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    }
    if (px) stbi_image_free(px);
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
    SpriteTex entry = spriteEntry(name); // dimensoes em cache (sem QueryTexture por frame)
    SDL_Texture* t = entry.tex;
    if (!t || w <= 0 || h <= 0) return;
    int tw = entry.w, th = entry.h;
    if (tw <= 0 || th <= 0) return;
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

// v0.13.0: foto "cover" com cantos ARREDONDADOS (mesma linha do card):
// miolo em 1 retângulo, zonas de canto em faixas com recuo circular.
static inline void drawSpriteCoverRounded(const std::string& name, int x, int y, int w, int h,
                                          int radius, Uint8 alpha = 255, double focusY = 0.06) {
    SpriteTex entry = spriteEntry(name);
    SDL_Texture* t = entry.tex;
    if (!t || w <= 0 || h <= 0) return;
    int tw = entry.w, th = entry.h;
    if (tw <= 0 || th <= 0) return;
    double dstRatio = double(w) / double(h);
    double srcRatio = double(tw) / double(th);
    SDL_Rect src{0, 0, tw, th};
    if (srcRatio > dstRatio) {
        int cropW = std::max(1, int(std::round(double(th) * dstRatio)));
        src.x = (tw - cropW) / 2; src.w = cropW;
    } else if (srcRatio < dstRatio) {
        int cropH = std::max(1, int(std::round(double(tw) / dstRatio)));
        src.y = std::max(0, std::min(th - cropH, int((th - cropH) * focusY)));
        src.h = cropH;
    }
    SDL_SetTextureColorMod(t, 255, 255, 255);
    SDL_SetTextureAlphaMod(t, alpha);
    int r = std::max(0, std::min(radius, std::min(w / 2, h / 2)));
    auto strip = [&](int dy, int sh, int inset) {
        if (sh <= 0 || w - 2 * inset <= 0) return;
        SDL_Rect s{src.x + int(double(src.w) * inset / w),
                   src.y + int(double(src.h) * dy / h),
                   std::max(1, int(double(src.w) * (w - 2 * inset) / w)),
                   std::max(1, int(double(src.h) * sh / h))};
        SDL_Rect d{x + inset + g_shakeOx, y + dy + g_shakeOy, w - 2 * inset, sh};
        SDL_RenderCopy(g_ren, t, &s, &d);
    };
    if (r == 0) { strip(0, h, 0); }
    else {
        const int step = 2;
        for (int dy = 0; dy < r; dy += step) {
            double ddy = double(r) - (dy + step / 2.0);
            int inset = int(ceil(double(r) - sqrt(std::max(0.0, double(r * r) - ddy * ddy))));
            strip(dy, std::min(step, r - dy), inset);
            strip(h - dy - std::min(step, r - dy), std::min(step, r - dy), inset);
        }
        strip(r, h - 2 * r, 0);
    }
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
#include "ui_card.h"
#include "ui_seal.h"
#include "ui_layout.h"
static inline void rebuildBgTex() {
    if (!g_ren) return;
    // v0.12.0: fundo procedural gerado na resolucao de saida (1280x720
    // portatil, 1920x1080 dock) em vez de 320x180 esticado; a chave
    // inclui a escala p/ regenerar ao trocar dock<->portatil.
    float fs = std::max(0.5f, std::min(2.0f, g_renderScale));
    Uint32 key = (Uint32(C_BG.r) << 16) | (Uint32(C_BG.g) << 8) | Uint32(C_BG.b)
               | (Uint32(int(fs * 100.0f)) << 24);
    if (g_bgTex && g_bgColorKey == key) return;
    if (g_bgTex) { SDL_DestroyTexture(g_bgTex); g_bgTex = nullptr; }
    const int bw = int(1280.0f * fs), bh = int(720.0f * fs);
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
    if (g_alphaGradTex) { SDL_DestroyTexture(g_alphaGradTex); g_alphaGradTex = nullptr; }
    if (g_bgTex) { SDL_DestroyTexture(g_bgTex); g_bgTex = nullptr; }
    for (auto& kv : g_textCache) if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    g_textCache.clear();
    for (auto& kv : g_sprites) if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
    g_sprites.clear();
    for (auto& kv : g_backgrounds) if (kv.second) SDL_DestroyTexture(kv.second);
    g_backgrounds.clear();
}

// ---------- Relógio do Sistema (HH:MM) estilo Nintendo Switch ----------
static inline time_t g_clockCachedMinute = -1;
static inline void invalidateClockCache() { g_clockCachedMinute = -1; }
static inline const std::string& currentClockHHMM() {
    static std::string cached = "--:--";
    time_t now = time(nullptr);
    if (now / 60 != g_clockCachedMinute) { // mesmo texto dentro do minuto
        g_clockCachedMinute = now / 60;
        struct tm lt{};
        localtime_r(&now, &lt);
        char buf[16];
        snprintf(buf, sizeof(buf), "%02d:%02d", lt.tm_hour, lt.tm_min);
        cached = buf;
    }
    return cached;
}

// ---------- Rodapé fixo estilo Console Pro (SPEC 4.3 — y = 656..720) ----------
#include "ui_footer.h"
#include "ui_scoreboard.h"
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
#include "ui_backdrop.h"


