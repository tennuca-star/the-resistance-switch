// The Resistance — protótipo NATIVO do menu (libnx + SDL2), 26/12/2026.
// Motivo: o motor nx.js vazava ~100 MiB por desenho de tela nova e deu
// tela de erro do Atmosphere. Aqui o desenho é nativo, como nos apps que
// funcionam tranquilos no aparelho do dono (ex.: OQB Updater, 13 MB).
// Escopo do protótipo: menu inicial + regras + configurações navegáveis,
// contador/log de memória e verificação de atualização ao abrir (sem aba
// ATUALIZAÇÕES; oferece Sim/Não; sem internet, silêncio). Partida entra
// na próxima etapa, reaproveitando as regras/bots do núcleo JS atual.
#include <switch.h>
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>
#include <malloc.h>
#include <pthread.h>
#include <atomic>
// Heap limitado a 256MiB (meta do guia: 50-150MB de uso): sem isto o
// libnx reserva quase toda a RAM do processo (log real v0.1.0:
// usada=3185MiB de total=3189MiB ja no boot) e sobra pouco para
// GPU/socket alocarem fora do heap.
extern "C" { size_t __nx_heap_size = 256 * 1024 * 1024; }
#include "update_check.h"
#include "game_core.h"
#include "sound_fx.h"
#include <random>
#include <algorithm>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

static const int W = 1280, H = 720;
static const char* kVersion = "0.4.0";
static SoundEngine g_sfx;

// v0.3.7: Touch opcional no modo portatil (SDL_FINGERDOWN -> hit-test reverso,
// respeitando modais/overlays e nunca furando o segurar (A) de segredos).
enum HitKind {
    HIT_BLOCK = 0, HIT_TITLE_ITEM, HIT_RULES_TAB, HIT_CONFIG_ITEM,
    HIT_SETUP_ITEM, HIT_GRID_CARD, HIT_PAUSE_ITEM,
    HIT_MODAL_A, HIT_MODAL_B, HIT_BACK, HIT_ADVANCE, HIT_HISTORY,
};
struct TouchHit { int x, y, w, h; int kind; int arg; };
static std::vector<TouchHit> g_hits;
static void addHit(int x, int y, int w, int h, int kind, int arg = 0) {
    g_hits.push_back({x, y, w, h, kind, arg});
}

// ---------- cores e temas selecionaveis (v0.4.0 OLED) ----------
struct Color { Uint8 r, g, b, a = 255; };
static Color hex(unsigned v, Uint8 a = 255) { return {Uint8(v >> 16), Uint8(v >> 8), Uint8(v), a}; }
static Color C_BG = hex(0x060911), C_CARD = hex(0x121A2A), C_CARD_TOP = hex(0x182236),
    C_CARD_FOCUS = hex(0x192842), C_BORDER = hex(0x243247), C_FOCUS = hex(0xFACC15),
    C_HEADER = hex(0x0B111E), C_TAB = hex(0x1A2436), C_PANEL = hex(0x0D1526), C_LINE = hex(0x1E2C44);
static const Color C_RES = hex(0x0EA5E9), C_RES_DEEP = hex(0x092B47), C_CMD = hex(0x38BDF8),
    C_SPY = hex(0xEF4444), C_SPY_DEEP = hex(0x3E0B14), C_TEXT = hex(0xF8FAFC),
    C_TEXT2 = hex(0x94A3B8), C_MUTED = hex(0x64748B), C_GREEN = hex(0x22C55E),
    C_DARK = hex(0x05070C), C_AMBER = hex(0xF59E0B);
static const char* kThemeNames[4] = {
    "OLED Clássico", "Ano Novo Dourado", "Natal Festivo", "Noite Neon"
};
static void applyTheme(int idx) {
    if (idx == 1) { // Ano Novo Dourado
        C_BG = hex(0x09080E); C_PANEL = hex(0x14111E); C_HEADER = hex(0x110E19);
        C_CARD = hex(0x1C1726); C_CARD_TOP = hex(0x241E30); C_CARD_FOCUS = hex(0x2B2235);
        C_BORDER = hex(0x4A3A24); C_LINE = hex(0x3A2E20); C_TAB = hex(0x241D2E); C_FOCUS = hex(0xFDE047);
    } else if (idx == 2) { // Natal Festivo
        C_BG = hex(0x060D09); C_PANEL = hex(0x0D1B14); C_HEADER = hex(0x0A150F);
        C_CARD = hex(0x13261D); C_CARD_TOP = hex(0x193125); C_CARD_FOCUS = hex(0x1E3A2C);
        C_BORDER = hex(0x2E5340); C_LINE = hex(0x234232); C_TAB = hex(0x172E23); C_FOCUS = hex(0xFACC15);
    } else if (idx == 3) { // Noite Neon
        C_BG = hex(0x070514); C_PANEL = hex(0x110B28); C_HEADER = hex(0x0D0820);
        C_CARD = hex(0x191138); C_CARD_TOP = hex(0x22174A); C_CARD_FOCUS = hex(0x291A58);
        C_BORDER = hex(0x432C7A); C_LINE = hex(0x321F5E); C_TAB = hex(0x211644); C_FOCUS = hex(0xF472B6);
    } else { // 0: OLED Classico
        C_BG = hex(0x060911); C_PANEL = hex(0x0D1526); C_HEADER = hex(0x0B111E);
        C_CARD = hex(0x121A2A); C_CARD_TOP = hex(0x182236); C_CARD_FOCUS = hex(0x192842);
        C_BORDER = hex(0x243247); C_LINE = hex(0x1E2C44); C_TAB = hex(0x1A2436); C_FOCUS = hex(0xFACC15);
    }
}
static const Color C_AVATAR[10] = {
    hex(0x38BDF8), hex(0xF472B6), hex(0x34D399), hex(0xFBBF24), hex(0xA78BFA),
    hex(0xFB7185), hex(0x2DD4BF), hex(0xFB923C), hex(0x818CF8), hex(0xA3E635),
};
// v0.3.6: visual completo da v1.1.7 portado p/ SDL2 60fps + Dock 1080p:
// 5 medalhoes + trilha de rejeicoes, cards com avatar + coroa + trilha M1..M5
// + selo ultimo voto + badge P1..P8, anel de segurar (A), cartas anti-cola,
// historico de deducao (Y) e efeitos leves (pulso, tremor, particulas).

// ---------- log (pasta única do dono) ----------
static FILE* g_log = nullptr;
static u64 g_bootTick = 0;
static double elapsedSec() { return double(armGetSystemTick() - g_bootTick) / armGetSystemTickFreq(); }
static void logLine(const std::string& s) {
    if (!g_log) return;
    fprintf(g_log, "[t=%.2fs] %s\n", elapsedSec(), s.c_str());
    fflush(g_log);
    fsync(fileno(g_log)); // sobrevive a fechamento abrupto: sabemos onde morreu
}
static double memUsedMiB() {
    // Uso REAL do heap (mallinfo), nao a reserva do processo:
    // svcGetInfo(UsedMemorySize) conta o heap reservado inteiro.
    return mallinfo().uordblks / 1048576.0;
}
static double memTotalMiB() {
    u64 v = 0;
    if (R_SUCCEEDED(svcGetInfo(&v, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0)))
        return v / 1048576.0;
    return -1;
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
        data.resize(n);
        ok = fread(data.data(), 1, n, f) == size_t(n) && stbtt_InitFont(&info, data.data(), 0);
        fclose(f);
        return ok;
    }
};
static Font g_fontDisplay, g_fontBody, g_fontBodyBold;
static SDL_Renderer* g_ren = nullptr;

struct TextTex { SDL_Texture* tex; int w, h; };
static std::map<std::string, TextTex> g_textCache;

static std::vector<unsigned int> utf8Decode(const std::string& s) {
    std::vector<unsigned int> out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        if (c < 0x80) { out.push_back(c); i += 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) { out.push_back(((c & 0x1F) << 6) | (s[i+1] & 0x3F)); i += 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) { out.push_back(((c & 0x0F) << 12) | ((s[i+1] & 0x3F) << 6) | (s[i+2] & 0x3F)); i += 3; }
        else { out.push_back('?'); i += 1; }
    }
    return out;
}

static TextTex renderText(Font& font, const std::string& text, int px, Color col) {
    if (!font.ok || !g_ren) return {nullptr, 0, 0}; // fonte faltando nunca derruba
    std::string key = std::to_string(px) + "|" + std::to_string((&font == &g_fontDisplay) ? 0 : (&font == &g_fontBody) ? 1 : 2)
        + "|" + std::to_string((col.r << 16) | (col.g << 8) | col.b) + "|" + text;
    auto it = g_textCache.find(key);
    if (it != g_textCache.end()) return it->second;
    if (g_textCache.size() > 600) { // teto simples: limpa e recria sob demanda
        for (auto& kv : g_textCache) SDL_DestroyTexture(kv.second.tex);
        g_textCache.clear();
    }
    auto cps = utf8Decode(text);
    float scale = stbtt_ScaleForPixelHeight(&font.info, float(px));
    int ascent, descent, lineGap;
    stbtt_GetFontVMetrics(&font.info, &ascent, &descent, &lineGap);
    int baseline = int(ascent * scale);
    int height = int((ascent - descent) * scale) + 2;
    int width = 0;
    for (size_t i = 0; i < cps.size(); i++) {
        int adv, lsb; stbtt_GetCodepointHMetrics(&font.info, cps[i], &adv, &lsb);
        width += int(adv * scale);
        if (i + 1 < cps.size()) width += int(stbtt_GetCodepointKernAdvance(&font.info, cps[i], cps[i+1]) * scale);
    }
    width += 4;
    std::vector<Uint32> pixels(size_t(width) * height, 0);
    int x = 2;
    for (size_t i = 0; i < cps.size(); i++) {
        int gw, gh, gx, gy;
        unsigned char* bmp = stbtt_GetCodepointBitmap(&font.info, scale, scale, cps[i], &gw, &gh, &gx, &gy);
        if (bmp) {
            for (int yy = 0; yy < gh; yy++)
                for (int xx = 0; xx < gw; xx++) {
                    int dx = x + gx + xx, dy = baseline + gy + yy;
                    if (dx < 0 || dy < 0 || dx >= width || dy >= height) continue;
                    Uint8 a = bmp[yy * gw + xx];
                    if (!a) continue;
                    Uint32& dst = pixels[size_t(dy) * width + dx];
                    Uint8 da = Uint8(dst >> 24);
                    Uint8 na = a > da ? a : da;
                    dst = (Uint32(na) << 24) | (Uint32(col.r) << 16) | (Uint32(col.g) << 8) | col.b;
                }
            stbtt_FreeBitmap(bmp, nullptr);
        }
        int adv, lsb; stbtt_GetCodepointHMetrics(&font.info, cps[i], &adv, &lsb);
        x += int(adv * scale);
        if (i + 1 < cps.size()) x += int(stbtt_GetCodepointKernAdvance(&font.info, cps[i], cps[i+1]) * scale);
    }
    if (width <= 0 || height <= 0 || width > 4096 || height > 512) return {nullptr, 0, 0};
    SDL_Surface* surf = SDL_CreateRGBSurfaceFrom(pixels.data(), width, height, 32, width * 4,
        0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    SDL_Texture* tex = surf ? SDL_CreateTextureFromSurface(g_ren, surf) : nullptr;
    if (surf) SDL_FreeSurface(surf);
    if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    TextTex tt{tex, width, height};
    g_textCache[key] = tt;
    return tt;
}
// align: 0 esquerda, 1 centro, 2 direita. y = centro vertical.
static void drawText(Font& font, const std::string& text, int px, Color col, int x, int y, int align = 0) {
    if (text.empty()) return;
    TextTex tt = renderText(font, text, px, col);
    if (!tt.tex) return;
    int dx = align == 1 ? x - tt.w / 2 : align == 2 ? x - tt.w : x;
    SDL_Rect dst{dx, y - tt.h / 2, tt.w, tt.h};
    SDL_RenderCopy(g_ren, tt.tex, nullptr, &dst);
}
static int textWidth(Font& font, const std::string& text, int px) {
    return renderText(font, text, px, C_TEXT).w;
}
static void drawWrapped(Font& font, const std::string& text, int px, Color col, int x, int y, int maxW, int lineH) {
    std::string line, word;
    auto flush = [&]() { if (!line.empty()) { drawText(font, line, px, col, x, y); y += lineH; line.clear(); } };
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

// ---------- formas e efeitos 60fps ----------
static int g_shakeOx = 0, g_shakeOy = 0;
static void setColor(Color c) { SDL_SetRenderDrawColor(g_ren, c.r, c.g, c.b, c.a); }
static void fillCircle(int cx, int cy, int r, Color c) {
    cx += g_shakeOx; cy += g_shakeOy;
    setColor(c);
    for (int dy = -r; dy <= r; dy++) {
        int dx = int(sqrt(double(r * r - dy * dy)));
        SDL_RenderDrawLine(g_ren, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}
static void strokeCircle(int cx, int cy, int r, int thick, Color c) {
    int steps = std::max(32, r * 2);
    for (int i = 0; i < steps; i++) {
        double a = (2.0 * 3.14159265 * i) / steps;
        int x = cx + int(cos(a) * r);
        int y = cy + int(sin(a) * r);
        fillCircle(x, y, std::max(1, thick / 2), c);
    }
}
static void drawHoldRing(int cx, int cy, int r, double progress, Color accent) {
    fillCircle(cx, cy, r + 6, C_HEADER);
    strokeCircle(cx, cy, r, 5, C_BORDER);
    double clamped = std::max(0.0, std::min(1.0, progress));
    if (clamped > 0.01) {
        int steps = std::max(12, int(clamped * 72));
        for (int i = 0; i <= steps; i++) {
            double a = -1.5707963 + (2.0 * 3.14159265 * clamped * i) / steps;
            int x = cx + int(cos(a) * r);
            int y = cy + int(sin(a) * r);
            fillCircle(x, y, 4, accent);
        }
    }
    drawText(g_fontDisplay, "A", 34, clamped > 0.05 ? accent : C_TEXT, cx + g_shakeOx, cy + 1 + g_shakeOy, 1);
}
static void roundedRect(int x, int y, int w, int h, int r, Color fill, Color border, int borderW = 2) {
    if (borderW > 0) { // borda: desenha maior por baixo
        roundedRect(x - borderW, y - borderW, w + 2 * borderW, h + 2 * borderW, r + borderW, border, border, 0);
    }
    int rx = x + g_shakeOx, ry = y + g_shakeOy;
    setColor(fill);
    SDL_Rect mid{rx + r, ry, w - 2 * r, h}; SDL_RenderFillRect(g_ren, &mid);
    SDL_Rect left{rx, ry + r, r, h - 2 * r}; SDL_RenderFillRect(g_ren, &left);
    SDL_Rect right{rx + w - r, ry + r, r, h - 2 * r}; SDL_RenderFillRect(g_ren, &right);
    fillCircle(x + r, y + r, r, fill); fillCircle(x + w - r - 1, y + r, r, fill);
    fillCircle(x + r, y + h - r - 1, r, fill); fillCircle(x + w - r - 1, y + h - r - 1, r, fill);
}
static void focusGlow(int x, int y, int w, int h, int r) {
    for (int i = 3; i >= 1; i--) {
        Color c = C_FOCUS; c.a = Uint8(26 * i);
        roundedRect(x - 4 * i, y - 4 * i, w + 8 * i, h + 8 * i, r + 4 * i, c, c, 0);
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
            setColor(c);
            SDL_Rect rc{int(pt.x), int(pt.y), pt.sz, pt.sz};
            SDL_RenderFillRect(g_ren, &rc);
        }
        g_shakeOx = savedOx; g_shakeOy = savedOy;
    }
};
static FxEngine g_fx;

// ---------- sprites ----------
static std::map<std::string, SDL_Texture*> g_sprites;
static SDL_Texture* sprite(const std::string& name) {
    auto it = g_sprites.find(name);
    if (it != g_sprites.end()) return it->second;
    std::string path = "romfs:/sprites/" + name + ".png";
    int w, h, comp;
    unsigned char* px = stbi_load(path.c_str(), &w, &h, &comp, 4);
    SDL_Texture* tex = nullptr;
    if (px && w > 0 && h > 0 && w <= 1024 && h <= 1024) { // texturas 1x, nunca gigantes
        SDL_Surface* s = SDL_CreateRGBSurfaceFrom(px, w, h, 32, w * 4,
            0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
        tex = s ? SDL_CreateTextureFromSurface(g_ren, s) : nullptr;
        if (s) SDL_FreeSurface(s);
        stbi_image_free(px);
        if (tex) SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    } else logLine("sprite nao carregou: " + path);
    g_sprites[name] = tex;
    return tex;
}
static void drawSprite(const std::string& name, int x, int y, int size) {
    SDL_Texture* t = sprite(name);
    if (!t) return;
    SDL_Rect dst{x, y, size, size};
    SDL_RenderCopy(g_ren, t, nullptr, &dst);
}


// ===== Vibração (HD Rumble via libnx hid) =====
// Código do dono: 1 pulso curto = time azul; 1 pulso forte/longo = time
// vermelho; 2 pulsos = papel especial. Sem duração na API: agenda por
// timestamp e envia só nas transições. Falha em silêncio.
enum class VibPattern { Short, LongStrong, Double, DemoAll };
struct Vibration {
    bool enabled = true; bool ready = false;
    void init(bool on) { enabled = on; ready = true; refresh(true); }
    void setEnabled(bool on) { enabled = on; if (!on) stopAll(); }
    void onToggleChanged(bool on) { setEnabled(on); if (on) pulse(0, VibPattern::Double); }
    void shutdown() { stopAll(); ready = false; }
    int connectedCount() const {
        int c = 0;
        for (int i = 0; i < 8; i++) if (slots[i].ok) c++;
        if (c == 0 && slots[8].ok) c = 1;
        return c;
    }
    void pulse(int playerIndex, VibPattern p, int side = -1) {
        if (!ready || !enabled || playerIndex < 0 || playerIndex > 7) return;
        int s = playerIndex;
        if (playerIndex == 0 && !slots[0].ok && slots[8].ok) s = 8;
        schedule(s, p, side);
    }
    void pulseAll(VibPattern p) {
        if (!ready || !enabled) return;
        bool any = false;
        for (int i = 0; i < 8; i++) {
            if (slots[i].ok) { schedule(i, p, -1); any = true; }
        }
        if (!any && slots[8].ok) schedule(8, p, -1);
    }
    void update() {
        if (!ready) return;
        u64 now = nowMs();
        if (now - lastRefreshMs >= 250) { lastRefreshMs = now; refresh(false); }
        for (int i = 0; i < 9; i++) {
            Slot& sl = slots[i];
            if (sl.segCount == 0) continue;
            int cur = -1;
            for (int k = 0; k < sl.segCount; k++)
                if (now >= sl.segs[k].startMs && now < sl.segs[k].endMs) { cur = k; break; }
            if (cur != sl.sentSeg) { sl.sentSeg = cur; send(sl, cur >= 0 ? sl.segs[cur].v : stopValue(), sl.side); }
            if (now >= sl.segs[sl.segCount - 1].endMs) { sl.segCount = 0; sl.sentSeg = -2; }
        }
    }
    void stopAll() {
        for (int i = 0; i < 9; i++) {
            slots[i].segCount = 0; slots[i].sentSeg = -2;
            if (slots[i].ok) send(slots[i], stopValue(), -1);
        }
    }
private:
    struct Seg { u64 startMs = 0, endMs = 0; HidVibrationValue v{}; };
    struct Slot {
        HidVibrationDeviceHandle handles[2]{}; int count = 0; u32 style = 0; bool ok = false;
        Seg segs[8]; int segCount = 0; int sentSeg = -2; int side = -1;
    };
    Slot slots[9]; u64 lastRefreshMs = 0;
    static u64 nowMs() { return armTicksToNs(armGetSystemTick()) / 1000000ULL; }
    static HidVibrationValue stopValue() { return {0.0f, 160.0f, 0.0f, 320.0f}; }
    static HidVibrationValue value(float amp) { return {amp, 160.0f, amp * 0.7f, 320.0f}; }
    static HidNpadIdType idOf(int slot) { return slot == 8 ? HidNpadIdType_Handheld : HidNpadIdType(slot); }
    void refresh(bool force) {
        for (int i = 0; i < 9; i++) {
            u32 set = hidGetNpadStyleSet(idOf(i)); u32 style = 0;
            const u32 prio[] = {HidNpadStyleTag_NpadFullKey, HidNpadStyleTag_NpadJoyDual,
                                HidNpadStyleTag_NpadJoyLeft, HidNpadStyleTag_NpadJoyRight,
                                HidNpadStyleTag_NpadHandheld};
            for (u32 t : prio) if (set & t) { style = t; break; }
            Slot& sl = slots[i];
            if (!force && style == sl.style) continue;
            if (sl.ok) send(sl, stopValue(), -1);
            sl.style = style; sl.ok = false; sl.count = 0; sl.segCount = 0; sl.sentSeg = -2;
            if (!style) continue;
            int count = (style == HidNpadStyleTag_NpadJoyLeft || style == HidNpadStyleTag_NpadJoyRight) ? 1 : 2;
            if (R_SUCCEEDED(hidInitializeVibrationDevices(sl.handles, count, idOf(i), HidNpadStyleTag(style)))) {
                sl.count = count; sl.ok = true;
            }
        }
    }
    void schedule(int slot, VibPattern p, int side) {
        Slot& sl = slots[slot];
        if (!sl.ok) return;
        u64 t = nowMs(); sl.side = side; sl.sentSeg = -2; sl.segCount = 0;
        auto add = [&](u64 off, u64 dur, float amp) {
            if (sl.segCount < 8) sl.segs[sl.segCount++] = {t + off, t + off + dur, value(amp)};
        };
        switch (p) {
            case VibPattern::Short: add(0, 110, 0.38f); break;
            case VibPattern::LongStrong: add(0, 480, 0.92f); break;
            case VibPattern::Double: add(0, 95, 0.58f); add(200, 95, 0.58f); break;
            case VibPattern::DemoAll:
                // 1) curto (azul), 2) forte (vermelho), 3) dois pulsos (especial)
                add(0, 110, 0.38f);
                add(560, 460, 0.92f);
                add(1420, 95, 0.58f);
                add(1620, 95, 0.58f);
                break;
        }
        update();
    }
    void send(Slot& sl, const HidVibrationValue& v, int side) {
        if (!sl.ok || sl.count <= 0) return;
        HidVibrationValue vals[2] = {stopValue(), stopValue()};
        for (int i = 0; i < sl.count; i++)
            if (side < 0 || side == i || sl.count == 1) vals[i] = v;
        hidSendVibrationValues(sl.handles, vals, sl.count);
    }
};
static Vibration g_vib;

// ---------- estado da UI ----------
enum Screen { SCR_TITLE, SCR_RULES, SCR_SETUP, SCR_GAME, SCR_NET };
static Screen g_screen = SCR_TITLE;
static int g_titleFocus = 0;
static int g_rulesTab = 0;            // 0 regras, 1 papeis, 2 controles, 3 config
static int g_configFocus = 0;
static long g_clicks = 0;
static bool g_rumble = true;
static int g_controlMode = 0;         // 0 1 controle, 1 multi, 2 duplas
static int g_themeIdx = 0;            // 0 OLED, 1 Ano Novo, 2 Natal, 3 Neon
static int g_timerOption = 0;         // 0 Desligado, 1 2min, 2 3min, 3 5min
static const char* kTimerLabels[4] = {"Desligado", "2 min", "3 min", "5 min"};
static int timerSecondsForOption(int opt) {
    if (opt == 1) return 120;
    if (opt == 2) return 180;
    if (opt == 3) return 300;
    return 0;
}
static double g_timerRem = 0.0;
static bool g_timerPaused = false;
static int g_timerLastBeep = -1;
static int g_shuffleLastSound = -1;
static bool g_updateModal = false, g_updateAnswered = false;
static std::string g_remoteVersion, g_toast, g_argv0;
static UpdateResult g_updateInfo;
static bool g_downloading = false, g_updateDone = false;
static bool g_updateFailed = false; static std::string g_updateFailStep, g_updateFailDetail;
static double g_updateDoneAt = 0;
static bool g_pendingModal = false; static std::string g_pendingVersion;
static std::atomic<bool> g_installing{false}, g_installDone{false}, g_installOk{false};
static std::string g_installDetail, g_installVersion;
static double g_installStart = 0; static bool g_installTimedOut = false;
static void* installThread(void*) {
    std::string pv, pd;
    bool ok = updateInstallPending(g_argv0, pv, pd);
    g_installVersion = pv; g_installDetail = pd; g_installOk = ok; g_installDone = true;
    return nullptr;
}
static DownloadStatus g_dlStatus;
static double g_toastUntil = 0;
static void toast(const std::string& s, double secs = 4) { g_toast = s; g_toastUntil = elapsedSec() + secs; }

// ---------- partida ----------
static std::mt19937 g_rng;
static game::GameState g_game;
static bool g_hasGame = false;
static bool g_hasSave = false;
// setup
static bool g_sel[18] = {1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0};
static bool g_botFlag[18] = {};
static int g_setupFocus = 0;          // 0..17 elenco, 18 modo, 19..22 papeis, 23 comecar
static game::Mode g_setupMode = game::Mode::Complete;
static game::RoleOptions g_setupOpts;
// fluxo na partida
static bool g_revealShown = false; static int g_revealVibratedFor = -1;
static double g_revealHold = 0.0; static bool g_revealHoldLocked = false;
static bool g_nightActive = false; static int g_nightStep = 0;
static std::vector<game::NarrationStep> g_nightSteps;
static int g_gridFocus = 0;
static std::vector<int> g_voteQueue; static int g_voteCursor = 0; static bool g_voteCurtain = true;
static std::vector<int> g_missionQueueUi; static int g_missionCursorUi = 0; static bool g_missionCurtain = true;
static bool g_missionSwapped = false; // anti-cola: ordem aleatoria esquerda/direita
static int g_missionChoice = -1;      // -1 neutro, 0 esquerda, 1 direita
static int g_missionRevealLastShown = 0;
static bool g_historyOpen = false; static int g_historyPage = 0;
static double g_botTimer = 0; static bool g_botActed = false;
static bool g_paused = false; static int g_pauseFocus = 0;
static double g_phaseStart = 0;

static const char* kSavePath = "sdmc:/switch/the-resistance/partida-salva.txt";
// v0.4.0: configuracoes persistem entre versoes (pasta unica, nunca
// tocada pelo atualizador): vibracao, controles, tema visual, cronometro.
static const char* kConfigPath = "sdmc:/switch/the-resistance/configuracoes.txt";
static void loadConfig() {
    FILE* f = fopen(kConfigPath, "rb"); if (!f) return;
    int r = 1, c = 0, th = 0, tm = 0;
    int got = fscanf(f, "%d %d %d %d", &r, &c, &th, &tm);
    if (got >= 1) {
        g_rumble = r != 0;
        if (got >= 2 && c >= 0 && c <= 2) g_controlMode = c;
        if (got >= 3 && th >= 0 && th <= 3) g_themeIdx = th;
        if (got >= 4 && tm >= 0 && tm <= 3) g_timerOption = tm;
    }
    fclose(f);
    applyTheme(g_themeIdx);
}
static void saveConfig() {
    std::string tmp = std::string(kConfigPath) + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w"); if (!f) return;
    fprintf(f, "%d %d %d %d\n", g_rumble ? 1 : 0, g_controlMode, g_themeIdx, g_timerOption);
    fflush(f); fsync(fileno(f)); fclose(f);
    remove(kConfigPath); rename(tmp.c_str(), kConfigPath);
}
static void autoSave() {
    if (!g_hasGame || g_game.phase == game::Phase::GameOver) return;
    FILE* f = fopen(kSavePath, "w");
    if (!f) return;
    std::string s = game::serialize(g_game);
    fwrite(s.data(), 1, s.size(), f); fflush(f); fsync(fileno(f)); fclose(f);
    g_hasSave = true;
}
static void clearSave() { remove(kSavePath); g_hasSave = false; }
static bool loadSave() {
    FILE* f = fopen(kSavePath, "rb");
    if (!f) return false;
    std::string s; char buf[4096]; size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) s.append(buf, n);
    fclose(f);
    game::GameState st;
    if (!game::deserialize(s, st)) return false;
    g_game = st; g_hasGame = true;
    g_setupMode = st.mode; g_setupOpts = st.roleOptions;
    return true;
}
static int selectedCount() { int c = 0; for (bool b : g_sel) if (b) c++; return c; }
static void startNewMatch() {
    std::vector<int> fam; std::vector<bool> bots;
    for (int i = 0; i < 18; i++) if (g_sel[i]) { fam.push_back(i); bots.push_back(g_botFlag[i]); }
    g_game = game::GameState();
    g_game.mode = g_setupMode; g_game.roleOptions = g_setupOpts;
    g_game.players = game::makePlayers(fam, bots);
    if (!game::startMatch(g_game, g_rng)) { toast("Não consegui começar. Confira o elenco (5 a 10)."); return; }
    g_hasGame = true; g_revealShown = false; g_revealVibratedFor = -1;
    g_nightActive = false; g_botActed = false; g_paused = false;
    g_screen = SCR_GAME; g_phaseStart = elapsedSec();
    autoSave();
    logLine("partida: comecou jogadores=" + std::to_string(g_game.players.size()));
}
static VibPattern patternForRole(game::Role r) {
    using namespace game;
    if (r == Role::Resistance) return VibPattern::Short;       // azul comum
    if (r == Role::Spy) return VibPattern::LongStrong;         // vermelho comum
    return VibPattern::Double;                                 // especial
}
static void vibrateForPlayer(int seat, VibPattern p) {
    // multi: controle do assento; duplas: lado do controle; 1 controle: P1
    if (g_controlMode == 1) g_vib.pulse(seat, p);
    else if (g_controlMode == 2) g_vib.pulse(seat / 2, p, seat % 2);
    else g_vib.pulse(0, p);
}
static Color roleColor(game::Role r) {
    const char* c = game::roleMeta(r).color; // #RRGGBB
    unsigned v = 0; sscanf(c + 1, "%x", &v); return hex(v);
}

// ---------- v0.3.4: icones de botao em cruz (estilo Zelda) ----------
// Controles do dono misturam layout Switch e Xbox: a POSICAO fisica
// manda, a letrinha so confirma. Quatro bolinhas em cruz, a da posicao
// destacada com a letra dentro (X cima, Y esquerda, A direita, B baixo).
static void drawButtonCross(int cx, int cy, char letter, int r = 13, Color accent = C_FOCUS) {
    struct P { char l; int dx, dy; };
    const P pos[4] = {{'X',0,-1},{'Y',-1,0},{'A',1,0},{'B',0,1}};
    int off = r + 3, dot = std::max(4, r * 2 / 5);
    for (auto& q : pos) {
        int x = cx + q.dx * off, y = cy + q.dy * off;
        if (q.l == letter) {
            fillCircle(x, y, r, accent);
            drawText(g_fontBodyBold, std::string(1, letter), r + 4, C_DARK, x, y + 1, 1);
        } else {
            fillCircle(x, y, dot, hex(0x334155));
            fillCircle(x, y, std::max(2, dot - 3), hex(0x1E293B));
        }
    }
}
static void drawShoulderIcon(int cx, int cy, const std::string& label, Color accent = C_FOCUS) {
    int w = label.size() > 1 ? 58 : 34;
    roundedRect(cx - w / 2, cy - 11, w, 22, 10, accent, accent, 0);
    drawText(g_fontBodyBold, label, 15, C_DARK, cx, cy + 1, 1);
}
static void drawDpadIcon(int cx, int cy, Color accent = C_FOCUS) {
    roundedRect(cx - 6, cy - 16, 12, 32, 4, hex(0x334155), hex(0x334155), 0);
    roundedRect(cx - 16, cy - 6, 32, 12, 4, hex(0x334155), hex(0x334155), 0);
    fillCircle(cx, cy, 4, accent);
}
// desenha o icone do token e devolve a largura ocupada
static int drawButtonToken(const std::string& tok, int cx, int cy) {
    if (tok.size() == 1 && (tok[0] == 'A' || tok[0] == 'B' || tok[0] == 'X' || tok[0] == 'Y')) {
        drawButtonCross(cx, cy, tok[0], 12); return 62;
    }
    if (tok == "L" || tok == "R" || tok == "L/R") { drawShoulderIcon(cx, cy, tok); return tok.size() > 1 ? 70 : 46; }
    if (tok == "D-Pad") { drawDpadIcon(cx, cy); return 44; }
    if (tok == "+" || tok == "-") {
        fillCircle(cx, cy, 13, C_FOCUS);
        drawText(g_fontBodyBold, tok, 18, C_DARK, cx, cy + 1, 1); return 38;
    }
    if (tok == "Segurar A") { drawButtonCross(cx - 34, cy, 'A', 12);
        drawText(g_fontBodyBold, "segurar", 15, C_FOCUS, cx + 8, cy + 1); return 118; }
    drawText(g_fontBodyBold, tok, 16, C_FOCUS, cx, cy + 1, 1);
    return textWidth(g_fontBodyBold, tok, 16) + 12;
}
// v0.3.4: icone Wi-Fi desenhado, cor = estado honesto da rede
static void drawWifiIcon(int cx, int cy, Color c, bool slash) {
    for (int i = 0; i < 3; i++) {
        int r = 7 + i * 7;
        for (double a = -2.35; a <= -0.79; a += 0.06) {
            int x = cx + int(cos(a) * r), y = cy + 8 + int(sin(a) * r);
            fillCircle(x, y, 2, c);
        }
    }
    fillCircle(cx, cy + 8, 3, c);
    if (slash) for (int i = -14; i <= 14; i++) fillCircle(cx + i, cy - i / 2, 2, hex(0xEF4444));
}
static void drawFooter(const std::vector<std::pair<std::string, std::string>>& items) {
    int y = 644;
    roundedRect(64, y, 1152, 40, 12, C_HEADER, C_BORDER, 1);
    int x = 96;
    for (auto& it : items) {
        int w = drawButtonToken(it.first, x + 24, y + 20);
        x += w + 2;
        drawText(g_fontBody, it.second, 17, C_TEXT2, x, y + 21);
        x += textWidth(g_fontBody, it.second, 17) + 36;
    }
}
static void drawBackdrop() {
    setColor(C_BG); SDL_RenderClear(g_ren);
    setColor(C_RES); SDL_Rect a{64, 36, 576, 4}; SDL_RenderFillRect(g_ren, &a);
    setColor(C_SPY); SDL_Rect b{640, 36, 576, 4}; SDL_RenderFillRect(g_ren, &b);
}
static void drawScoreBar(double t = 0.0) {
    // v0.3.6 HUD estilo v1.1.7: placar Azul x Vermelho, 5 medalhoes grandes
    // conectados por linha, tag 2 SABOTAGENS na M4 (7-10p) e trilha 1/5..5/5.
    const int hx = 64, hy = 42, hw = 1152, hh = 98;
    roundedRect(hx, hy, hw, hh, 14, C_HEADER, C_BORDER, 2);

    // Placar Resistencia (esquerda)
    roundedRect(hx + 14, hy + 14, 210, 70, 12, C_RES_DEEP, C_RES, 2);
    drawSprite("resistance_shield", hx + 24, hy + 27, 44);
    drawText(g_fontBodyBold, "RESISTÊNCIA", 14, C_CMD, hx + 76, hy + 34);
    drawText(g_fontDisplay, std::to_string(g_game.resistanceScore) + " / 3", 28, C_TEXT, hx + 76, hy + 62);

    // Placar Espioes (direita)
    roundedRect(hx + hw - 224, hy + 14, 210, 70, 12, C_SPY_DEEP, C_SPY, 2);
    drawSprite("spy_mask", hx + hw - 68, hy + 27, 44);
    drawText(g_fontBodyBold, "ESPIÕES", 14, hex(0xFCA5A5), hx + hw - 80, hy + 34, 2);
    drawText(g_fontDisplay, std::to_string(g_game.spyScore) + " / 3", 28, C_TEXT, hx + hw - 80, hy + 62, 2);

    // 5 Medalhoes de Missao no centro (y = 77)
    const int cy = hy + 36;
    const int spacing = 104;
    const int startX = W / 2 - 2 * spacing;
    setColor(C_BORDER);
    SDL_Rect line{startX + g_shakeOx, cy - 2 + g_shakeOy, 4 * spacing, 4};
    SDL_RenderFillRect(g_ren, &line);

    int nPlayers = std::max(5, int(g_game.players.size()));
    for (int i = 0; i < 5; i++) {
        int mx = startX + i * spacing;
        auto& r = g_game.missionResults[i];
        bool cur = i == g_game.missionIndex && g_game.phase != game::Phase::GameOver;
        game::MissionConfig mc; game::missionConfig(nPlayers, i, mc);

        if (mc.failsRequired > 1) {
            roundedRect(mx - 44, hy + 2, 88, 16, 6, hex(0x451A03), C_AMBER, 1);
            drawText(g_fontBodyBold, "2 SABOT.", 10, C_FOCUS, mx, hy + 10, 1);
        }

        if (cur) {
            double pulse = 0.70 + 0.30 * sin(t * 4.0);
            Color glow = C_FOCUS; glow.a = Uint8(160 * pulse);
            strokeCircle(mx, cy, 27, 4, glow);
        }
        Color fill = !r.completed ? C_CARD : (r.outcome == game::Faction::Resistance ? C_RES : C_SPY);
        Color rim = cur ? C_FOCUS : (!r.completed ? C_LINE : (r.outcome == game::Faction::Resistance ? C_CMD : hex(0xFCA5A5)));
        fillCircle(mx, cy, 23, rim);
        fillCircle(mx, cy, 20, fill);
        drawText(g_fontDisplay, std::to_string(mc.teamSize), 22,
                 r.completed ? C_DARK : (cur ? C_FOCUS : C_TEXT), mx + g_shakeOx, cy + 1 + g_shakeOy, 1);
    }

    // Trilha de Rejeicoes (1..5) abaixo dos medalhoes
    const int ry = hy + 78;
    drawText(g_fontBodyBold, "REJEIÇÕES:", 14, C_TEXT2, W / 2 - 196, ry, 2);
    for (int k = 0; k < 5; k++) {
        int rx = W / 2 - 172 + k * 72;
        bool active = k < g_game.consecutiveRejections;
        bool fifth = k == 4;
        Color fill = active ? C_SPY : (fifth ? hex(0x2A0E16) : C_CARD);
        Color border = active ? hex(0xFCA5A5) : (fifth ? C_SPY : C_LINE);
        roundedRect(rx, ry - 11, 60, 22, 10, fill, border, active || fifth ? 2 : 1);
        std::string lbl = fifth ? "5/5!" : (std::to_string(k + 1) + "/5");
        drawText(g_fontBodyBold, lbl, 13, active ? C_DARK : (fifth ? C_SPY : C_MUTED), rx + 30, ry + 1, 1);
    }
}

// ---------- HOME: hub de estrategia (banner esquerda, cartoes direita) ----------
struct HomeItem { const char* label; const char* sub; const char* sprite; Color color; bool big; int action; };
static std::vector<HomeItem> homeItems() {
    std::vector<HomeItem> v;
    if (g_hasSave) v.push_back({"CONTINUAR PARTIDA", "Retomar de onde parou", "commander_star", C_GREEN, true, 5});
    v.push_back({"NOVA PARTIDA", "Elenco, modo e bots", "resistance_shield", C_RES, true, 0});
    v.push_back({"REGRAS", "Como jogar e papéis", "bodyguard_shield", C_CMD, true, 1});
    v.push_back({"Configurações", "Vibração e controles", "deep_cover", hex(0x14B8A6), false, 6});
    v.push_back({"Verificar atualização", "Busca versão nova", "resistance_shield", C_GREEN, false, 2});
    v.push_back({"Rede — diagnóstico", "Sondas e erros", "deep_cover", C_AMBER, false, 3});
    v.push_back({"Sair", "Volta ao Switch", "spy_mask", hex(0x94A3B8), false, 4});
    return v;
}
static double easeOut(double x) { return 1 - pow(1 - std::min(1.0, std::max(0.0, x)), 3); }
static void drawTitle(double t) {
    // v0.3.4 home repaginada: nome gigante, NOVA PARTIDA dominante,
    // entrada orquestrada (banner sobe, cartoes entram em cascata),
    // foco com pulso suave. Um momento de motion, resto quieto.
    double enter = easeOut(t / 0.7);
    int bannerY = 56 + int((1 - enter) * 26);
    roundedRect(64, bannerY, 496, 576, 20, C_PANEL, C_LINE, 1);
    setColor(C_RES); SDL_Rect h1{64, bannerY, 248, 6}; SDL_RenderFillRect(g_ren, &h1);
    setColor(C_SPY); SDL_Rect h2{312, bannerY, 248, 6}; SDL_RenderFillRect(g_ren, &h2);
    int bob = int(sin(t * 1.8) * 5);
    int cy = bannerY + 138;
    fillCircle(196, cy, 92, hex(0x0B2239));
    fillCircle(428, cy, 92, hex(0x2A0E16));
    drawSprite("resistance_shield", 196 - 78, cy - 78 + bob, 156);
    drawSprite("spy_mask", 428 - 78, cy - 78 - bob, 156);
    int vsPulse = int(sin(t * 2.6) * 2);
    roundedRect(276, cy - 22 + vsPulse, 72, 44, 12, C_CARD, C_FOCUS, 2);
    drawText(g_fontDisplay, "VS", 26, C_FOCUS, 312, cy + 1 + vsPulse, 1);
    drawText(g_fontDisplay, "T H E", 26, C_TEXT2, 312, bannerY + 272, 1);
    // nome com sombra azul/vermelha deslocada (duelo no proprio titulo)
    drawText(g_fontDisplay, "RESISTANCE", 64, hex(0x075985), 309, bannerY + 324, 1);
    drawText(g_fontDisplay, "RESISTANCE", 64, hex(0x7F1D1D), 315, bannerY + 324, 1);
    drawText(g_fontDisplay, "RESISTANCE", 64, C_TEXT, 312, bannerY + 322, 1);
    drawText(g_fontBody, "5 a 10 jogadores. Quem é o espião?", 21, C_TEXT2, 312, bannerY + 376, 1);
    drawText(g_fontBodyBold, "Azul completa 3 missões.", 19, C_RES, 312, bannerY + 424, 1);
    drawText(g_fontBodyBold, "Vermelho sabota 3 — ou força 5 rejeições.", 19, C_SPY, 312, bannerY + 452, 1);
    // status de rede honesto: icone Wi-Fi colorido + texto curto.
    // Verde SO quando o GitHub respondeu; ambar = tentando/sem resposta;
    // vermelho = sem rede. Nunca "conectado" sem resposta real.
    int net = updateNetState();
    Color netCol = net == 1 ? C_GREEN : net == 3 ? hex(0xEF4444) : C_AMBER;
    if (net == 0 || net == 2) { // pulso enquanto tenta
        double a = 0.65 + 0.35 * sin(t * 4.0);
        netCol.a = Uint8(255 * a);
    }
    std::string st = updateNetStatus();
    int pillW = std::min(430, textWidth(g_fontBodyBold, st, 17) + 84);
    int pillX = 312 - pillW / 2, pillY = bannerY + 496;
    roundedRect(pillX, pillY, pillW, 40, 20, C_HEADER, C_LINE, 1);
    drawWifiIcon(pillX + 30, pillY + 16, netCol, net == 3);
    drawText(g_fontBodyBold, st, 17, net == 1 ? C_GREEN : C_TEXT2, pillX + 58, pillY + 21);
    drawText(g_fontBody, "v" + std::string(kVersion), 15, C_MUTED, 312, bannerY + 556, 1);
    // cartoes horizontais direita: primeiro grande domina
    auto items = homeItems();
    int x = 592, y = 56, w = 624;
    static double lift[8] = {};
    for (int i = 0; i < int(items.size()); i++) {
        bool hero = i == 0;
        bool compact = items.size() > 6; // com Continuar, encolhe p/ caber
        int h = hero ? (compact ? 96 : 112) : items[i].big ? (compact ? 78 : 88) : (compact ? 48 : 52);
        double target = g_titleFocus == i ? 8 : 0;
        lift[i] += (target - lift[i]) * 0.25;
        double cardEnter = easeOut((t - 0.08 * i) / 0.55);
        int bx = x + int(lift[i]) + int((1 - cardEnter) * 46);
        bool f = g_titleFocus == i;
        if (f) {
            double pulse = 0.75 + 0.25 * sin(t * 3.2);
            for (int k = 3; k >= 1; k--) {
                Color c = C_FOCUS; c.a = Uint8(22 * k * pulse);
                roundedRect(bx - 4 * k, y - 4 * k, w + 8 * k, h + 8 * k, 16 + 4 * k, c, c, 0);
            }
        }
        roundedRect(bx, y, w, h, 16, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_LINE, f ? 3 : 1);
        roundedRect(bx, y, hero ? 14 : 10, h, 5, items[i].color, items[i].color, 0);
        int isz = hero ? 80 : items[i].big ? 62 : 38;
        int iconBob = f ? int(sin(t * 3.0) * 3) : 0;
        drawSprite(items[i].sprite, bx + 26, y + (h - isz) / 2 + iconBob, isz);
        int tx = bx + 26 + isz + 22;
        drawText(g_fontDisplay, items[i].label, hero ? 40 : items[i].big ? 32 : 22,
                 f ? C_FOCUS : C_TEXT, tx, y + (items[i].big ? (hero ? 44 : 38) : h / 2));
        if (items[i].big)
            drawText(g_fontBody, items[i].sub, 19, C_TEXT2, tx, y + (hero ? 82 : 68));
        if (f) drawButtonCross(bx + w - 52, y + h / 2, 'A', 15);
        addHit(bx, y, w, h, HIT_TITLE_ITEM, i);
        y += h + (items.size() > 6 ? 9 : 11);
    }
    drawFooter({{"D-Pad", "Escolher"}, {"A", "Confirmar"}, {"+", "Sair"}});
}
static void drawPanelShell(const std::string& title, const std::string& sub) {
    roundedRect(64, 48, 1152, 584, 18, C_PANEL, C_LINE, 1);
    drawText(g_fontDisplay, title, 36, C_TEXT, 96, 90);
    if (!sub.empty()) drawText(g_fontBody, sub, 19, C_TEXT2, 96, 126);
    drawText(g_fontBody, "v" + std::string(kVersion), 16, C_MUTED, 1184, 90, 2);
}
static void drawPadIcon(int cx, int cy, int scale, Color c, bool pair) {
    // icone de controle desenhado: corpo + botoes
    int w = 34 * scale, h = 20 * scale;
    roundedRect(cx - w / 2, cy - h / 2, w, h, 9 * scale, C_CARD, c, 2);
    fillCircle(cx - w / 4, cy, 3 * scale, c);
    fillCircle(cx + w / 4, cy - 4 * scale, 3 * scale, C_FOCUS);
    fillCircle(cx + w / 4 + 7 * scale, cy + 2 * scale, 3 * scale, C_SPY);
    if (pair) drawText(g_fontBodyBold, "x2", 16, c, cx + w / 2 + 16, cy);
}
static void drawRules() {
    drawPanelShell("Regras e configurações", "L e R trocam de aba. B volta. (Touch funciona no portátil!)");
    const char* tabs[4] = {"REGRAS", "PAPÉIS", "CONTROLES", "CONFIGURAÇÕES"};
    for (int i = 0; i < 4; i++) {
        int tw = 262, tx = 96 + i * (tw + 14), ty = 146;
        bool active = g_rulesTab == i;
        roundedRect(tx, ty, tw, 48, 12, active ? C_RES : C_TAB, active ? C_RES : C_LINE, 1);
        drawText(g_fontDisplay, tabs[i], 19, active ? C_DARK : C_TEXT2, tx + tw / 2, ty + 25, 1);
        addHit(tx, ty, tw, 48, HIT_RULES_TAB, i);
    }
    int bx = 96, by = 214, bw = 1088;
    if (g_rulesTab == 0) {
        struct R { const char* t; const char* d; Color c; };
        R rows[5] = {
            {"Objetivo", "Azul completa 3 missões. Vermelho sabota 3 ou força 5 rejeições seguidas.", C_RES},
            {"Equipe e voto", "O líder monta a equipe. Maioria aprova; empate rejeita e o líder passa.", C_CMD},
            {"Missão secreta", "Quem foi à missão joga carta escondida. Um sabotador já derruba a missão.", C_SPY},
            {"Missão 4", "Com 7 a 10 jogadores, a 4ª missão precisa de 2 sabotagens para falhar.", C_AMBER},
            {"Modo Completo", "Comandante conhece os espiões. Se o azul vencer, o Assassino tem 1 tiro.", hex(0xA855F7)},
        };
        for (int i = 0; i < 5; i++) {
            int ry = by + i * 82;
            roundedRect(bx, ry, bw, 70, 12, C_CARD, C_LINE, 1);
            roundedRect(bx, ry, 10, 70, 5, rows[i].c, rows[i].c, 0);
            drawText(g_fontDisplay, rows[i].t, 24, C_TEXT, bx + 30, ry + 24);
            drawText(g_fontBody, rows[i].d, 20, C_TEXT2, bx + 30, ry + 52);
        }
    } else if (g_rulesTab == 1) {
        game::Role roles[8] = {game::Role::Resistance, game::Role::Commander, game::Role::Bodyguard,
            game::Role::Spy, game::Role::Assassin, game::Role::FalseCommander,
            game::Role::DeepCover, game::Role::BlindSpy};
        for (int i = 0; i < 8; i++) {
            int col = i % 2, row = i / 2;
            int rx = bx + col * (bw / 2 + 8), ry = by + row * 104, rw = bw / 2 - 8;
            auto meta = game::roleMeta(roles[i]);
            roundedRect(rx, ry, rw, 92, 12, C_CARD, C_LINE, 1);
            drawSprite(meta.spriteKey, rx + 14, ry + 16, 60);
            drawText(g_fontDisplay, meta.name, 23, roleColor(roles[i]), rx + 90, ry + 28);
            drawWrapped(g_fontBody, meta.summary, 17, C_TEXT2, rx + 90, ry + 56, rw - 110, 21);
        }
    } else if (g_rulesTab == 2) {
        struct R { const char* k; const char* d; };
        R rows[5] = {
            {"D-Pad / Analógico", "Navegar e escolher (toque na tela funciona no portátil)"},
            {"A", "Confirmar (botão da direita). Segurar revela seu papel"},
            {"B", "Voltar (botão de baixo) ou rejeitar voto"},
            {"(+) / (-) / Y", "Confirmar equipe  •  Pausar e salvar  •  Histórico (Y)"},
            {"L / R", "Trocar de aba e páginas do histórico"},
        };
        for (int i = 0; i < 5; i++) {
            int ry = by + i * 62;
            roundedRect(bx, ry, bw, 52, 12, C_CARD, C_LINE, 1);
            if (std::string(rows[i].k) == "A" || std::string(rows[i].k) == "B")
                drawButtonCross(bx + 56, ry + 26, rows[i].k[0], 13);
            else if (std::string(rows[i].k) == "L / R") drawShoulderIcon(bx + 56, ry + 26, "L/R");
            else if (std::string(rows[i].k).rfind("D-Pad", 0) == 0) drawDpadIcon(bx + 56, ry + 26);
            else drawText(g_fontDisplay, rows[i].k, 21, C_FOCUS, bx + 26, ry + 27);
            drawText(g_fontBody, rows[i].d, 19, C_TEXT, bx + 380, ry + 27);
        }
        int ry = by + 5 * 62 + 6;
        roundedRect(bx, ry, bw, 92, 12, hex(0x14102A), hex(0xA855F7), 2);
        drawText(g_fontDisplay, "Vibração conta seu time (individual por controle!)", 24, hex(0xC084FC), bx + 26, ry + 28);
        drawText(g_fontBody, "1 pulso curto = azul  •  1 pulso forte = vermelho  •  2 pulsos = papel especial",
                 20, C_TEXT, bx + 26, ry + 64);
    } else {
        const char* ctrl[3] = {"1 controle (passa e joga)", "Multi-controle (até 8)", "Duplas (2 por controle)"};
        std::string labels[6] = {"Vibração", "Controles", "Tema visual", "Cronômetro", "Testar vibração", "Apagar partida salva"};
        std::string values[6] = {
            g_rumble ? "Ligada" : "Desligada",
            ctrl[g_controlMode],
            kThemeNames[g_themeIdx],
            kTimerLabels[g_timerOption],
            "Sentir os 3 sinais",
            g_hasSave ? "Existe uma salva" : "Nenhuma"
        };
        for (int i = 0; i < 6; i++) {
            int ry = by + 4 + i * 66;
            bool f = g_configFocus == i;
            if (f) focusGlow(bx + 60, ry, bw - 120, 56, 12);
            roundedRect(bx + 60, ry, bw - 120, 56, 12, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_LINE, f ? 3 : 1);
            if (i == 1) drawPadIcon(bx + 124, ry + 28, 1, C_CMD, g_controlMode == 2);
            drawText(g_fontDisplay, labels[i], 23, f ? C_FOCUS : C_TEXT, bx + (i == 1 ? 186 : 92), ry + 29);
            int vw = textWidth(g_fontBodyBold, values[i], 18) + 36;
            roundedRect(bx + bw - 92 - vw, ry + 11, vw, 34, 17, C_PANEL, C_LINE, 1);
            drawText(g_fontBodyBold, values[i], 18, C_TEXT, bx + bw - 92 - vw / 2, ry + 29, 1);
            addHit(bx + 60, ry, bw - 120, 56, HIT_CONFIG_ITEM, i);
        }
    }
    addHit(64, 644, 1152, 40, HIT_BACK, 0);
    drawFooter({{"L/R", "Trocar aba"}, {"D-Pad", "Navegar"}, {"A", "Selecionar"}, {"B", "Voltar"}});
}
static void drawNet() {
    drawPanelShell("Rede — diagnóstico", "Fotografe esta tela se algo não conectar.");
    auto lines = updateNetPanelLines();
    if (lines.empty()) drawText(g_fontBody, "Aguardando as sondas de rede...", 20, C_TEXT2, 96, 200);
    int start = lines.size() > 14 ? int(lines.size()) - 14 : 0;
    int y = 196;
    for (int i = start; i < int(lines.size()); i++, y += 30) {
        std::string line = lines[i];
        if (line.size() > 104) line = line.substr(0, 104);
        Color col = C_TEXT2;
        if (line.find("FALHOU") != std::string::npos || line.find("sem servidor") != std::string::npos) col = hex(0xFCA5A5);
        else if (line.find("OK") != std::string::npos || line.find("FUNCIONOU") != std::string::npos) col = hex(0x86EFAC);
        else if (line.find("instala-pendente") != std::string::npos) col = C_FOCUS;
        drawText(g_fontBody, line, 17, col, 96, y);
    }
    addHit(64, 644, 1152, 40, HIT_BACK, 0);
    drawFooter({{"B", "Voltar"}});
}
// ---------- SETUP ----------
static void drawSetup() {
    drawPanelShell("Nova partida", "Escolha quem joga (5 a 10). X marca bot. Depois aperte COMEÇAR.");
    int n = selectedCount();
    game::MissionTableRow row; game::missionTable(std::max(5, std::min(10, n)), row);
    drawText(g_fontDisplay, std::to_string(n) + " jogadores", 30, n >= 5 && n <= 10 ? C_GREEN : C_SPY, 96, 168);
    drawText(g_fontBody, std::to_string(row.resistance) + " azul  •  " + std::to_string(row.spies) + " vermelho",
             20, C_TEXT2, 360, 168);
    // grade do elenco 6x3
    for (int i = 0; i < 18; i++) {
        int col = i % 6, r = i / 6;
        int x = 96 + col * 138, y = 196 + r * 84, w = 126, h = 72;
        bool f = g_setupFocus == i;
        if (f) focusGlow(x, y, w, h, 12);
        roundedRect(x, y, w, h, 12, g_sel[i] ? hex(0x12314A) : C_CARD,
                    f ? C_FOCUS : (g_sel[i] ? C_RES : C_LINE), f ? 3 : (g_sel[i] ? 2 : 1));
        if (g_sel[i]) fillCircle(x + 14, y + 14, 5, C_AVATAR[i % 10]);
        drawText(g_fontBodyBold, game::kFamilyRoster[i], 19, g_sel[i] ? C_TEXT : C_MUTED, x + w / 2, y + 28, 1);
        if (g_sel[i]) drawText(g_fontBody, g_botFlag[i] ? "BOT" : "humano", 15,
                               g_botFlag[i] ? C_AMBER : C_GREEN, x + w / 2, y + 54, 1);
        addHit(x, y, w, h, HIT_SETUP_ITEM, i);
    }
    // opcoes
    struct Opt { std::string label; std::string value; bool on; };
    bool complete = g_setupMode == game::Mode::Complete;
    Opt opts[6] = {
        {"Modo", complete ? "Completo" : "Clássico", complete},
        {"Guarda-Costas", g_setupOpts.bodyguard ? "Sim" : "Não", g_setupOpts.bodyguard},
        {"Falso Comandante", g_setupOpts.falseCommander ? "Sim" : "Não", g_setupOpts.falseCommander},
        {"Espião Infiltrado", g_setupOpts.deepCover ? "Sim" : "Não", g_setupOpts.deepCover},
        {"Espião Cego", g_setupOpts.blindSpy ? "Sim" : "Não", g_setupOpts.blindSpy},
        {"COMEÇAR A PARTIDA", "", true},
    };
    for (int i = 0; i < 6; i++) {
        int idx = 18 + i;
        int x = 96 + (i % 3) * 362, y = 464 + (i / 3) * 76, w = 348, h = 62;
        bool f = g_setupFocus == idx;
        bool start = i == 5;
        if (f) focusGlow(x, y, w, h, 12);
        roundedRect(x, y, w, h, 12, start ? C_GREEN : (f ? C_CARD_FOCUS : C_CARD),
                    f ? C_FOCUS : C_LINE, f ? 3 : 1);
        drawText(g_fontDisplay, opts[i].label, start ? 24 : 20,
                 start ? C_DARK : (f ? C_FOCUS : C_TEXT), x + (start ? w / 2 : 20), y + h / 2 + 1, start ? 1 : 0);
        if (!start) drawText(g_fontBodyBold, opts[i].value, 19, opts[i].on ? C_GREEN : C_MUTED, x + w - 20, y + h / 2 + 1, 2);
        addHit(x, y, w, h, HIT_SETUP_ITEM, idx);
    }
    addHit(64, 644, 1152, 40, HIT_BACK, 0);
    drawFooter({{"D-Pad", "Navegar"}, {"A", "Entrar/sair"}, {"X", "Bot sim/não"}, {"B", "Voltar"}});
}

// ---------- PARTIDA (desenho v1.1.7 nativo) ----------
static void drawPlayerGrid(int focus, const std::vector<int>& marked, Color markColor,
                           const std::vector<int>& dimmed, int topY = 192, double t = 0.0,
                           bool showVoteStatus = false) {
    static double convokeLift[10] = {};
    int n = int(g_game.players.size());
    int cols = n <= 6 ? 3 : (n <= 8 ? 4 : 5);
    int gapX = 16, gapY = 18;
    int w = (1152 - (cols - 1) * gapX) / cols;
    int h = 198;
    for (int i = 0; i < n; i++) {
        int col = i % cols, r = i / cols;
        auto& p = g_game.players[i];
        bool isMarked = std::find(marked.begin(), marked.end(), i) != marked.end();
        bool isDim = std::find(dimmed.begin(), dimmed.end(), i) != dimmed.end();
        bool isLeader = (i == g_game.leaderIndex);
        bool f = focus == i;
        double liftTarget = isMarked ? -8.0 : 0.0;
        if (i < 10) convokeLift[i] += (liftTarget - convokeLift[i]) * 0.24;
        int x = 64 + col * (w + gapX), y = topY + r * (h + gapY) + (i < 10 ? int(convokeLift[i]) : 0);
        int cx = x + w / 2;

        if (f) {
            double pulse = 0.72 + 0.28 * sin(t * 4.2);
            for (int k = 3; k >= 1; k--) {
                Color c = C_FOCUS; c.a = Uint8(22 * k * pulse);
                roundedRect(x - 4 * k, y - 4 * k, w + 8 * k, h + 8 * k, 14 + 4 * k, c, c, 0);
            }
        }
        Color bg = isMarked ? hex(0x0E2E4D) : (f ? C_CARD_FOCUS : C_CARD);
        Color border = f ? C_FOCUS : (isMarked ? markColor : (isLeader ? hex(0xA16207) : C_BORDER));
        int bw = f ? 3 : (isMarked ? 3 : (isLeader ? 2 : 1));
        roundedRect(x, y, w, h, 14, bg, border, bw);

        // Barra dourada no topo para o Lider (ou ciano brilhante quando convocado)
        if (isLeader) {
            roundedRect(x + 2, y + 2, w - 4, 6, 3, C_FOCUS, C_FOCUS, 0);
        } else if (isMarked) {
            roundedRect(x + 2, y + 2, w - 4, 6, 3, markColor, markColor, 0);
        }

        // Badge canto superior esquerdo: CPU ou P1..P8 / C1..C4
        if (p.isBot) {
            roundedRect(x + 10, y + 12, 46, 22, 6, hex(0x1E293B), hex(0x64748B), 1);
            drawText(g_fontBodyBold, "CPU", 12, hex(0xCBD5E1), x + 33, y + 23, 1);
        } else if (g_controlMode == 1 && i < 8) {
            roundedRect(x + 10, y + 12, 42, 22, 6, hex(0x0F2A44), C_CMD, 1);
            drawText(g_fontBodyBold, "P" + std::to_string(i + 1), 12, C_CMD, x + 31, y + 23, 1);
        } else if (g_controlMode == 2 && i < 8) {
            roundedRect(x + 10, y + 12, 42, 22, 6, hex(0x0F2A44), C_CMD, 1);
            drawText(g_fontBodyBold, "C" + std::to_string(i / 2 + 1), 12, C_CMD, x + 31, y + 23, 1);
        }

        // Badge do ultimo voto no canto superior direito (V verde / X vermelho)
        if (p.lastVote >= 0) {
            Color vc = p.lastVote == 1 ? C_GREEN : C_SPY;
            fillCircle(x + w - 22, y + 23, 12, vc);
            drawText(g_fontBodyBold, p.lastVote == 1 ? "V" : "X", 14, C_DARK,
                     x + w - 22 + g_shakeOx, y + 24 + g_shakeOy, 1);
        }

        // Retrato ficticio do agente (agent_0..agent_9) com anel de destaque
        int avY = y + 58;
        Color avCol = isDim ? C_MUTED : C_AVATAR[p.id % 10];
        fillCircle(cx, avY, 31, isLeader ? C_FOCUS : (isMarked ? markColor : avCol));
        std::string agKey = "agent_" + std::to_string(p.id % 10);
        if (sprite(agKey)) {
            drawSprite(agKey, cx - 28 + g_shakeOx, avY - 28 + g_shakeOy, 56);
        } else {
            fillCircle(cx, avY, 26, avCol);
            std::string init = p.name.empty() ? "?" : p.name.substr(0, 1);
            drawText(g_fontDisplay, init, 26, C_DARK, cx + g_shakeOx, avY + 1 + g_shakeOy, 1);
        }

        if (isLeader) {
            drawSprite("leader_crown", cx - 15 + g_shakeOx, y + 4 + g_shakeOy, 30);
            roundedRect(cx - 38, y + 81, 76, 18, 6, hex(0x422006), C_FOCUS, 1);
            drawText(g_fontBodyBold, "LÍDER", 11, C_FOCUS, cx, y + 90, 1);
        }

        // Nome do primo (legivel a 3m da TV)
        std::string disp = p.name.size() > 12 ? p.name.substr(0, 11) : p.name;
        drawText(g_fontDisplay, disp, 22, isDim ? C_MUTED : C_TEXT, cx + g_shakeOx, y + 114 + g_shakeOy, 1);

        // Trilha visual M1..M5 (deducao imediata, marca registrada da v1.1.7!)
        int pillW = (w >= 240) ? 32 : 26;
        int pillGap = 5;
        int totalW = 5 * pillW + 4 * pillGap;
        int sx = cx - totalW / 2;
        int ty = y + 134;
        for (int m = 0; m < 5; m++) {
            const auto& mr = g_game.missionResults[m];
            bool inMission = mr.completed &&
                std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
            Color pFill = hex(0x0B1220);
            Color pBorder = hex(0x1E293B);
            Color pTxt = hex(0x475569);
            if (inMission) {
                if (mr.outcome == game::Faction::Resistance) {
                    pFill = C_RES; pBorder = hex(0x7DD3FC); pTxt = C_DARK;
                } else {
                    pFill = C_SPY; pBorder = hex(0xFCA5A5); pTxt = C_DARK;
                }
            }
            int px = sx + m * (pillW + pillGap);
            roundedRect(px, ty, pillW, 20, 6, pFill, pBorder, 1);
            drawText(g_fontBodyBold, "M" + std::to_string(m + 1), 11, pTxt,
                     px + pillW / 2 + g_shakeOx, ty + 11 + g_shakeOy, 1);
        }

        // Selo inferior: CONVOCADO (destaque claro) ou VOTOU
        if (showVoteStatus && g_game.votes[i] >= 0) {
            roundedRect(cx - 56, y + 163, 112, 26, 8, hex(0x14532D), C_GREEN, 2);
            drawText(g_fontBodyBold, "VOTOU", 14, hex(0xDCFCE7), cx, y + 176, 1);
        } else if (isMarked) {
            roundedRect(cx - 72, y + 162, 144, 28, 9, markColor, C_FOCUS, 2);
            drawText(g_fontBodyBold, "CONVOCADO", 14, C_DARK, cx, y + 176, 1);
        } else if (showVoteStatus) {
            drawText(g_fontBody, "aguardando...", 13, C_MUTED, cx, y + 176, 1);
        }
        addHit(x, y, w, h, HIT_GRID_CARD, i);
    }
}
static void drawCurtain(const std::string& who, const std::string& hint, double holdProgress = -1.0) {
    roundedRect(240, 162, 800, 446, 20, C_PANEL, C_BORDER, 2);
    drawSprite("spy_mask", W / 2 - 58, 184, 116);
    drawText(g_fontBodyBold, "PASSE O CONTROLE PARA", 20, C_TEXT2, W / 2, 322, 1);
    drawText(g_fontDisplay, who, 48, C_FOCUS, W / 2, 376, 1);
    drawText(g_fontBody, hint, 20, C_TEXT, W / 2, 428, 1);
    if (holdProgress >= 0.0) {
        drawHoldRing(W / 2, 506, 40, holdProgress, C_FOCUS);
        drawText(g_fontBody, "Ninguém mais deve olhar a tela.", 16, C_MUTED, W / 2, 578, 1);
    } else {
        drawText(g_fontBody, "Ninguém mais deve olhar a tela.", 18, C_MUTED, W / 2, 482, 1);
    }
}
static void drawHistoryOverlay() {
    setColor({3, 5, 10, 232}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(64, 42, 1152, 586, 18, C_PANEL, C_FOCUS, 2);
    drawText(g_fontDisplay, "HISTÓRICO DE DEDUÇÃO E VOTOS", 28, C_FOCUS, 96, 82);

    int perPage = 7;
    int totalPages = std::max(1, (int(g_game.history.size()) + perPage - 1) / perPage);
    if (g_historyPage >= totalPages) g_historyPage = totalPages - 1;
    if (g_historyPage < 0) g_historyPage = 0;
    drawText(g_fontBodyBold, "Página " + std::to_string(g_historyPage + 1) + " / " + std::to_string(totalPages),
             17, C_TEXT2, 1184, 82, 2);

    int hy = 126;
    drawText(g_fontBodyBold, "MISSÃO", 14, C_TEXT2, 92, hy);
    drawText(g_fontBodyBold, "LÍDER", 14, C_TEXT2, 178, hy);
    drawText(g_fontBodyBold, "EQUIPE ESCALADA", 14, C_TEXT2, 304, hy);
    drawText(g_fontBodyBold, "APROVARAM", 14, C_GREEN, 594, hy);
    drawText(g_fontBodyBold, "REJEITARAM", 14, C_SPY, 820, hy);
    drawText(g_fontBodyBold, "RESULTADO", 14, C_TEXT2, 1040, hy);

    if (g_game.history.empty()) {
        drawText(g_fontBody, "Nenhuma votação registrada ainda nesta partida.", 22, C_MUTED, W / 2, 340, 1);
    } else {
        auto joinNames = [&](const std::vector<int>& ids, size_t maxChars) {
            std::string s;
            for (size_t i = 0; i < ids.size(); i++) {
                if (i) s += ", ";
                int id = ids[i];
                std::string nm = (id >= 0 && id < int(g_game.players.size())) ? g_game.players[id].name : "?";
                if (nm.size() > 8) nm = nm.substr(0, 8);
                s += nm;
            }
            if (s.empty()) return std::string("-");
            return s.size() > maxChars ? s.substr(0, maxChars - 1) + "." : s;
        };
        int start = g_historyPage * perPage;
        int end = std::min(int(g_game.history.size()), start + perPage);
        for (int idx = start; idx < end; idx++) {
            const auto& e = g_game.history[idx];
            int ry = 172 + (idx - start) * 60;
            roundedRect(86, ry - 22, 1108, 48, 10, (idx % 2 == 0) ? C_CARD : C_HEADER, C_LINE, 1);
            drawText(g_fontDisplay, "M" + std::to_string(e.missionNumber), 17, C_TEXT, 98, ry + 2);
            std::string ldr = (e.leaderId >= 0 && e.leaderId < int(g_game.players.size()))
                ? g_game.players[e.leaderId].name : "?";
            drawText(g_fontBodyBold, ldr.size() > 10 ? ldr.substr(0, 10) : ldr, 15, C_TEXT, 178, ry + 2);
            drawText(g_fontBody, joinNames(e.teamIds, 28), 15, C_CMD, 304, ry + 2);
            drawText(g_fontBody, joinNames(e.approverIds, 22), 14, hex(0x86EFAC), 594, ry + 2);
            drawText(g_fontBody, joinNames(e.rejecterIds, 22), 14, hex(0xFCA5A5), 820, ry + 2);

            std::string res = "REJEITADA";
            Color rc = C_SPY;
            if (e.approved) {
                if (e.hasMissionOutcome) {
                    if (e.missionOutcome == game::Faction::Resistance) {
                        res = "SUCESSO (" + std::to_string(e.sabotageCount) + "X)";
                        rc = C_RES;
                    } else {
                        res = "SABOTADA (" + std::to_string(e.sabotageCount) + "X)";
                        rc = C_SPY;
                    }
                } else {
                    res = "APROVADA";
                    rc = C_GREEN;
                }
            }
            drawText(g_fontDisplay, res, 15, rc, 1040, ry + 2);
        }
    }
    drawFooter({{"L/R", "Mudar página"}, {"Y", "Fechar histórico"}, {"B", "Voltar"}});
}
static void drawGame(double t) {
    using namespace game;
    drawScoreBar(t);
    Phase ph = g_game.phase;
    if (g_nightActive) {
        auto& st = g_nightSteps[g_nightStep];
        unsigned v = 0; sscanf(st.accent.c_str() + 1, "%x", &v);
        roundedRect(180, 162, 920, 446, 20, C_PANEL, hex(v), 2);
        drawText(g_fontBodyBold, st.badge + "  •  PASSO " + std::to_string(g_nightStep + 1) +
                 " DE " + std::to_string(g_nightSteps.size()), 18, hex(v), W / 2, 198, 1);
        drawSprite(st.spriteKey, W / 2 - 74, 224, 148);
        drawWrapped(g_fontDisplay, st.title, 32, C_TEXT, 230, 404, 820, 40);
        drawWrapped(g_fontBody, st.script, 21, C_TEXT2, 230, 494, 820, 28);
        drawFooter({{"A", "Próximo passo"}, {"-", "Pausar"}});
        return;
    }
    if (ph == Phase::RoleReveal) {
        int seat = g_game.revealQueue[g_game.revealCursor];
        auto& p = g_game.players[seat];
        if (!g_revealShown) {
            drawCurtain(p.name, "Segure o botão da direita (A) até completar o anel.", g_revealHold / 0.65);
            drawFooter({{"Segurar A", "Revelar papel"}, {"-", "Pausar"}});
        } else {
            auto meta = roleMeta(p.role);
            Color c = roleColor(p.role);
            bool isSpy = p.faction == Faction::Spy;
            Color bg = isSpy ? C_SPY_DEEP : C_RES_DEEP;
            Color teamCol = isSpy ? C_SPY : C_RES;
            roundedRect(250, 152, 780, 470, 20, bg, teamCol, 4);
            // Banner gigante de faccao p/ iniciantes a 3m da TV
            roundedRect(280, 166, 720, 44, 12, teamCol, C_FOCUS, 2);
            drawText(g_fontDisplay, isSpy ? "TIME VERMELHO — ESPIÃO" : "TIME AZUL — RESISTÊNCIA",
                     24, C_DARK, W / 2, 189, 1);
            drawSprite(meta.spriteKey, W / 2 - 58, 220, 116);
            drawText(g_fontBodyBold, p.name + ", SEU PAPEL SECRETO:", 17, C_TEXT2, W / 2, 354, 1);
            drawText(g_fontDisplay, meta.name, 40, c, W / 2, 396, 1);
            drawWrapped(g_fontBody, meta.summary, 18, C_TEXT, 300, 442, 680, 24);
            auto know = knowledgeFor(p, g_game.players);
            std::string line = know.headline;
            if (!know.known.empty()) {
                line += ": ";
                for (size_t i = 0; i < know.known.size(); i++) { if (i) line += ", "; line += know.known[i].name; }
            }
            roundedRect(290, 518, 700, 78, 12, C_HEADER, C_FOCUS, 2);
            drawWrapped(g_fontBodyBold, line, 18, C_FOCUS, 310, 544, 660, 24);
            drawFooter({{"A", "Memorizei, esconder"}, {"-", "Pausar"}});
        }
        return;
    }
    if (ph == Phase::TeamProposal) {
        MissionConfig mc; currentMissionConfig(g_game, mc);
        auto& leader = g_game.players[g_game.leaderIndex];
        roundedRect(64, 146, 1152, 38, 10, C_PANEL, C_LINE, 1);
        std::string ribbon = leader.isBot
            ? (leader.name + " (CPU) está escolhendo a equipe da Missão " + std::to_string(g_game.missionIndex + 1) + "...")
            : ("LÍDER " + leader.name + ": convoque " + std::to_string(mc.teamSize) + " agentes (" +
               std::to_string(g_game.proposedTeam.size()) + "/" + std::to_string(mc.teamSize) + ")");
        drawText(g_fontDisplay, ribbon, 20, C_TEXT, 86, 166);
        int rightX = 1196;
        if (g_timerOption > 0) {
            int remSec = std::max(0, int(ceil(g_timerRem)));
            char tbuf[32];
            if (g_timerPaused) snprintf(tbuf, sizeof(tbuf), "PAUSADO %02d:%02d", remSec / 60, remSec % 60);
            else if (remSec == 0) snprintf(tbuf, sizeof(tbuf), "TEMPO ESGOTADO!");
            else snprintf(tbuf, sizeof(tbuf), "DEBATE %02d:%02d", remSec / 60, remSec % 60);
            bool urgent = !g_timerPaused && remSec <= 10;
            bool warn = !g_timerPaused && remSec <= 30;
            Color tCol = urgent ? C_SPY : (warn ? C_AMBER : C_GREEN);
            if (urgent && int(t * 4.0) % 2 == 0) tCol = C_FOCUS;
            int tw = textWidth(g_fontBodyBold, tbuf, 16) + 28;
            roundedRect(rightX - tw, 151, tw, 28, 10, urgent ? C_SPY_DEEP : C_HEADER, tCol, 2);
            drawText(g_fontBodyBold, tbuf, 16, urgent ? C_TEXT : tCol, rightX - tw / 2, 166, 1);
            rightX -= tw + 14;
        }
        if (g_controlMode > 0) {
            std::string padInfo = std::to_string(g_vib.connectedCount()) + "/8 controles";
            drawText(g_fontBodyBold, padInfo, 16, C_CMD, rightX, 166, 2);
        } else if (mc.failsRequired > 1) {
            drawText(g_fontBodyBold, "Missão 4 exige 2 sabotagens!", 16, C_AMBER, rightX, 166, 2);
        }
        drawPlayerGrid(leader.isBot ? -1 : g_gridFocus, g_game.proposedTeam, C_RES, {}, 192, t, false);
        if (g_timerOption > 0)
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar"}, {"X", "Pausar tempo"}, {"Y", "Histórico"}});
        else
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar equipe"}, {"Y", "Histórico"}, {"-", "Pausar"}});
        return;
    }
    if (ph == Phase::TeamVote) {
        if (g_game.voteBannerActive) {
            auto& vr = g_game.lastVoteResult;
            roundedRect(240, 176, 800, 412, 20, vr.approved ? hex(0x0B2A1A) : C_SPY_DEEP,
                        vr.approved ? C_GREEN : C_SPY, 3);
            drawText(g_fontDisplay, vr.approved ? "EQUIPE APROVADA!" : "EQUIPE REJEITADA!", 46,
                     vr.approved ? C_GREEN : C_SPY, W / 2, 246, 1);
            drawText(g_fontDisplay, std::to_string(vr.approvals) + " APROVARAM   •   " +
                     std::to_string(vr.rejections) + " REJEITARAM", 24, C_TEXT, W / 2, 316, 1);
            std::string team;
            for (size_t i = 0; i < vr.teamIds.size(); i++) { if (i) team += ", "; team += g_game.players[vr.teamIds[i]].name; }
            drawText(g_fontBody, "Equipe: " + team, 21, C_TEXT2, W / 2, 378, 1);
            if (!vr.approved)
                drawText(g_fontBodyBold, "Rejeições seguidas: " + std::to_string(g_game.consecutiveRejections) +
                         "/5. Na quinta, os Espiões vencem!", 20, C_AMBER, W / 2, 434, 1);
            drawText(g_fontBody, "Os selos de voto (V/X) já aparecem nos cards!", 17, C_MUTED, W / 2, 520, 1);
            drawFooter({{"A", vr.approved ? "Ir à missão" : "Próximo líder"}, {"Y", "Histórico"}, {"-", "Pausar"}});
            return;
        }
        // Em Multi-Controle com 2+ controles conectados, mostra a mesa ao vivo enquanto todos votam simultaneamente!
        if (g_controlMode > 0 && g_vib.connectedCount() >= 2) {
            roundedRect(64, 148, 1152, 36, 10, C_PANEL, C_CMD, 1);
            drawText(g_fontDisplay, "VOTAÇÃO SIMULTÂNEA (" + std::to_string(g_vib.connectedCount()) +
                     "/8 CONTROLES): cada controle aperta (A) Aprovar ou (B) Rejeitar!", 18, C_TEXT, 86, 167);
            drawPlayerGrid(-1, g_game.proposedTeam, C_RES, {}, 192, t, true);
            drawFooter({{"A", "Aprovar (seu controle)"}, {"B", "Rejeitar (seu controle)"}, {"Y", "Histórico"}, {"-", "Pausar"}});
            return;
        }
        if (g_voteCursor < int(g_voteQueue.size())) {
            int seat = g_voteQueue[g_voteCursor];
            if (g_voteCurtain) {
                std::string team;
                for (size_t i = 0; i < g_game.proposedTeam.size(); i++) { if (i) team += ", "; team += g_game.players[g_game.proposedTeam[i]].name; }
                drawCurtain(g_game.players[seat].name, "Equipe proposta: " + team);
                drawFooter({{"A", "Votar em segredo"}, {"Y", "Histórico"}, {"-", "Pausar"}});
            } else {
                roundedRect(240, 182, 800, 390, 20, C_PANEL, C_BORDER, 2);
                drawText(g_fontDisplay, g_game.players[seat].name + ", seu voto secreto", 36, C_TEXT, W / 2, 248, 1);
                roundedRect(310, 326, 300, 130, 16, hex(0x0B2A1A), C_GREEN, 3);
                drawButtonCross(380, 391, 'A', 15); drawText(g_fontDisplay, "APROVO", 30, C_GREEN, 496, 392, 1);
                roundedRect(670, 326, 300, 130, 16, C_SPY_DEEP, C_SPY, 3);
                drawButtonCross(740, 391, 'B', 15); drawText(g_fontDisplay, "REJEITO", 30, C_SPY, 856, 392, 1);
                drawFooter({{"A", "Aprovar"}, {"B", "Rejeitar"}});
            }
        } else {
            drawText(g_fontDisplay, "Contando os votos...", 36, C_TEXT, W / 2, 330, 1);
            drawFooter({{"-", "Pausar"}});
        }
        return;
    }
    if (ph == Phase::MissionExecution) {
        if (g_missionCursorUi < int(g_missionQueueUi.size())) {
            int seat = g_missionQueueUi[g_missionCursorUi];
            if (g_missionCurtain) {
                drawCurtain(g_game.players[seat].name, "Você foi à missão. Jogue sua carta em segredo.");
                drawFooter({{"A", "Abrir terminal"}, {"-", "Pausar"}});
            } else {
                // v0.3.6 ANTI-COLA (v1.1.7): duas cartas sempre IDENTICAS visualmente
                // com ordem esquerda/direita sorteada, evitando vazar faccao pelo layout!
                roundedRect(190, 168, 900, 434, 20, C_PANEL, C_BORDER, 2);
                drawText(g_fontDisplay, g_game.players[seat].name + " — TERMINAL DE MISSÃO", 30, C_TEXT, W / 2, 214, 1);
                drawText(g_fontBody, "Use Esquerda/Direita para escolher e aperte (A) para confirmar.", 18, C_TEXT2, W / 2, 250, 1);

                bool leftIsSuccess = !g_missionSwapped;
                for (int side = 0; side < 2; side++) {
                    bool isSuccess = (side == 0) ? leftIsSuccess : !leftIsSuccess;
                    int cx = side == 0 ? 300 : 680;
                    int cy = 286, cw = 300, ch = 264;
                    bool f = (g_missionChoice == side);
                    if (f) focusGlow(cx, cy, cw, ch, 16);
                    roundedRect(cx, cy, cw, ch, 16, isSuccess ? C_RES_DEEP : C_SPY_DEEP,
                                f ? C_FOCUS : (isSuccess ? C_RES : C_SPY), f ? 4 : 2);
                    drawSprite(isSuccess ? "card_success" : "card_sabotage", cx + cw / 2 - 58, cy + 32, 116);
                    drawText(g_fontDisplay, isSuccess ? "SUCESSO" : "SABOTAR", 30,
                             isSuccess ? C_RES : C_SPY, cx + cw / 2, cy + 186, 1);
                    drawText(g_fontBodyBold, f ? "APERTE (A) PARA ENVIAR" : "SELECIONE COM D-PAD", 15,
                             f ? C_FOCUS : C_TEXT2, cx + cw / 2, cy + 228, 1);
                }
                drawFooter({{"D-Pad", "Escolher carta"}, {"A", "Confirmar envio"}});
            }
        } else {
            drawText(g_fontDisplay, "A missão está acontecendo...", 36, C_TEXT, W / 2, 330, 1);
            drawFooter({{"-", "Pausar"}});
        }
        return;
    }
    if (ph == Phase::MissionReveal) {
        bool ok = g_game.missionRevealOutcome == Faction::Resistance;
        int n = int(g_game.missionRevealCards.size());
        const double kShuffleDur = 1.8;
        double elapsed = std::max(0.0, t - g_phaseStart);
        bool shuffling = elapsed < kShuffleDur;
        if (shuffling) {
            int sTick = int(elapsed / 0.52);
            if (sTick != g_shuffleLastSound) {
                g_shuffleLastSound = sTick;
                g_sfx.play(Sfx::Shuffle);
                g_vib.pulseAll(VibPattern::Short);
            }
            drawText(g_fontDisplay, "EMBARALHANDO CARTAS EM SEGREDO...", 36, C_FOCUS, W / 2, 188, 1);
            drawText(g_fontBody, "A ordem é misturada para ninguém saber quem jogou o quê.", 20, C_TEXT2, W / 2, 226, 1);
            double prog = elapsed / kShuffleDur;
            double spread = sin(prog * 3.14159265);
            for (int i = 0; i < n; i++) {
                double base = W / 2 - n * 82 + i * 164;
                double orbX = sin(elapsed * 9.5 + i * 1.65) * 150.0 * spread;
                double orbY = cos(elapsed * 8.0 + i * 2.1) * 34.0 * spread;
                int x = int(base * (1.0 - spread * 0.55) + (W / 2 - 72) * (spread * 0.55) + orbX);
                int y = 266 + int(orbY);
                roundedRect(x, y, 144, 214, 16, C_CARD, C_FOCUS, 3);
                drawSprite("deep_cover", x + 22, y + 36, 100);
                drawText(g_fontDisplay, "?", 28, C_FOCUS, x + 72, y + 174, 1);
            }
            drawFooter({{"Y", "Histórico"}, {"-", "Pausar"}});
            return;
        }
        int shown = std::min(n, int((elapsed - kShuffleDur) / 1.2) + 1);
        if (shown > g_missionRevealLastShown && shown <= n) {
            g_missionRevealLastShown = shown;
            bool isSuc = g_game.missionRevealCards[shown - 1] == 1;
            int cardX = W / 2 - n * 82 + (shown - 1) * 164 + 72;
            g_fx.pulse(cardX, 365, isSuc ? C_RES : C_SPY, 130, 0.45);
            if (!isSuc) {
                g_sfx.play(Sfx::Sabotage);
                g_fx.shake(11.0, 0.32);
                g_vib.pulseAll(VibPattern::LongStrong);
            } else {
                g_sfx.play(Sfx::Success);
                g_vib.pulseAll(VibPattern::Short);
            }
        }
        drawText(g_fontDisplay, "MISSÃO " + std::to_string(g_game.missionIndex + 1) +
                 (shown >= n ? (ok ? " — SUCESSO DA RESISTÊNCIA!" : " — SABOTADA PELOS ESPIÕES!") : " — REVELANDO CARTAS..."),
                 38, shown >= n ? (ok ? C_RES : C_SPY) : C_FOCUS, W / 2, 188, 1);
        for (int i = 0; i < n; i++) {
            int x = W / 2 - n * 82 + i * 164;
            bool success = g_game.missionRevealCards[i] == 1;
            bool vis = i < shown;
            roundedRect(x, 250, 144, 214, 16, vis ? (success ? C_RES_DEEP : C_SPY_DEEP) : C_CARD,
                        vis ? (success ? C_RES : C_SPY) : C_LINE, 3);
            drawSprite(vis ? (success ? "card_success" : "card_sabotage") : "deep_cover", x + 22, 286, 100);
            drawText(g_fontDisplay, vis ? (success ? "SUCESSO" : "SABOTAGEM") : "?", 18,
                     vis ? (success ? C_RES : C_SPY) : C_MUTED, x + 72, 424, 1);
        }
        if (shown >= n)
            drawText(g_fontBodyBold, std::to_string(g_game.missionRevealSabotages) + " sabotagem(ns). " +
                     (g_game.missionRevealFailsRequired > 1 ? "Esta missão precisava de 2 para falhar." : ""),
                     22, C_TEXT, W / 2, 514, 1);
        drawFooter({{"A", shown >= n ? "Continuar" : "Aguarde revelar..."}, {"Y", "Histórico"}, {"-", "Pausar"}});
        return;
    }
    if (ph == Phase::Assassination) {
        auto& assassin = g_game.players[g_game.assassinId];
        roundedRect(64, 148, 1152, 36, 10, C_SPY_DEEP, C_SPY, 2);
        drawText(g_fontDisplay, assassin.isBot
                 ? ("TIRO FINAL: " + assassin.name + " (CPU) está mirando no Comandante...")
                 : ("TIRO FINAL — " + assassin.name + ": descubra o Comandante (1 tiro só)!"),
                 20, C_TEXT, 86, 167);
        drawPlayerGrid(assassin.isBot ? -1 : g_gridFocus, {}, C_SPY, {g_game.assassinId}, 192, t, false);
        drawFooter({{"D-Pad", "Mirar"}, {"A", "Atirar"}, {"Y", "Histórico"}, {"-", "Pausar"}});
        return;
    }
    if (ph == Phase::GameOver) {
        bool blue = g_game.winner == Faction::Resistance;
        drawSprite(blue ? "resistance_shield" : "spy_mask", W / 2 - 54, 152, 108);
        drawText(g_fontDisplay, blue ? "A RESISTÊNCIA VENCEU!" : "OS ESPIÕES VENCERAM!", 42,
                 blue ? C_RES : C_SPY, W / 2, 284, 1);
        const char* why = "";
        switch (g_game.winReason) {
            case WinReason::FiveRejections: why = "Cinco equipes rejeitadas seguidas."; break;
            case WinReason::ThreeSabotagedMissions: why = "Três missões sabotadas."; break;
            case WinReason::ThreeSuccessfulMissions: why = "Três missões de sucesso."; break;
            case WinReason::CommanderAssassinated: why = "O Assassino acertou o Comandante!"; break;
            case WinReason::AssassinationMissed: why = "O Assassino errou o tiro."; break;
            default: break;
        }
        drawText(g_fontBody, why, 21, C_TEXT2, W / 2, 326, 1);
        int n = int(g_game.players.size());
        int cols = n <= 6 ? 3 : (n <= 8 ? 4 : 5);
        int gw = (1152 - (cols - 1) * 14) / cols;
        for (int i = 0; i < n; i++) {
            int col = i % cols, r = i / cols;
            int x = 64 + col * (gw + 14), y = 362 + r * 124;
            auto& p = g_game.players[i];
            auto meta = roleMeta(p.role);
            roundedRect(x, y, gw, 110, 12, p.faction == Faction::Spy ? C_SPY_DEEP : C_RES_DEEP, roleColor(p.role), 2);
            drawSprite(meta.spriteKey, x + 12, y + 23, 64);
            drawText(g_fontDisplay, p.name, 20, C_TEXT, x + 86, y + 38);
            drawText(g_fontBodyBold, meta.shortName, 17, roleColor(p.role), x + 86, y + 72);
        }
        drawFooter({{"A", "Revanche"}, {"Y", "Histórico"}, {"B", "Voltar ao menu"}});
        return;
    }
    drawText(g_fontDisplay, "Preparando a mesa...", 34, C_TEXT, W / 2, 330, 1);
    drawFooter({{"-", "Pausar"}});
}
static void drawPause() {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({3, 5, 10, 224}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(360, 146, 560, 428, 20, C_PANEL, C_FOCUS, 2);
    drawText(g_fontDisplay, "PAUSA", 38, C_TEXT, W / 2, 196, 1);
    roundedRect(408, 228, 464, 34, 10, hex(0x14532D), C_GREEN, 1);
    drawText(g_fontBodyBold, "PARTIDA SALVA AUTOMATICAMENTE", 15, hex(0xDCFCE7), W / 2, 246, 1);
    const char* items[3] = {"Continuar jogando", "Regras e configurações", "Salvar e ir ao menu"};
    for (int i = 0; i < 3; i++) {
        int y = 286 + i * 82;
        bool f = g_pauseFocus == i;
        if (f) focusGlow(420, y, 440, 64, 12);
        roundedRect(420, y, 440, 64, 12, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_LINE, f ? 3 : 1);
        drawText(g_fontDisplay, items[i], 23, f ? C_FOCUS : C_TEXT, W / 2, y + 33, 1);
        addHit(420, y, 440, 64, HIT_PAUSE_ITEM, i);
    }
}

// ---------- modais de atualizacao (mantidos da 0.2.4 + Touch) ----------
static void drawModalShell(Color accent) {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
    setColor({3, 5, 10, 224}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(280, 210, 720, 300, 20, C_PANEL, accent, 2);
}
static void drawModalButton(int x, int y, int w, const std::string& label, bool primary) {
    roundedRect(x, y, w, 60, 12, primary ? C_GREEN : C_CARD, primary ? C_GREEN : C_LINE, 1);
    std::string text = label; char letter = 0;
    if (label.size() > 4 && label[0] == '(' && label[2] == ')') { letter = label[1]; text = label.substr(4); }
    int tw = textWidth(g_fontDisplay, text, 22);
    int startX = x + (w - tw - (letter ? 66 : 0)) / 2;
    if (letter) drawButtonCross(startX + 26, y + 30, letter, 13, primary ? C_DARK : C_FOCUS);
    drawText(g_fontDisplay, text, 22, primary ? C_DARK : C_TEXT, startX + (letter ? 66 : 0), y + 31);
    addHit(x, y, w, 60, letter == 'B' ? HIT_MODAL_B : HIT_MODAL_A, 0);
}
static void drawInstalling(double t) {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "INSTALANDO ATUALIZAÇÃO", 32, C_TEXT, W / 2, 282, 1);
    drawText(g_fontBody, "Trocando o arquivo do jogo. Não feche o Switch.", 18, C_TEXT2, W / 2, 332, 1);
    int dots = int(t * 2) % 4; std::string d = "Aguarde";
    for (int i = 0; i < dots; i++) d += ".";
    drawText(g_fontBody, d, 17, C_FOCUS, W / 2, 386, 1);
    roundedRect(420, 424, 440, 10, 5, C_CARD, C_CARD, 0);
    int px = 420 + int((sin(t * 2.2) * 0.5 + 0.5) * 320);
    roundedRect(px, 424, 120, 10, 5, C_FOCUS, C_FOCUS, 0);
}
static void drawDownloadModal() {
    drawModalShell(C_FOCUS);
    if (g_updateDone) {
        drawText(g_fontDisplay, "Atualização instalada!", 34, C_GREEN, W / 2, 282, 1);
        drawText(g_fontBody, "Versão v" + g_remoteVersion + " instalada no arquivo do jogo.", 19, C_TEXT, W / 2, 336, 1);
        int resta = std::max(0, 3 - int(elapsedSec() - g_updateDoneAt));
        drawText(g_fontBody, "O jogo reabre sozinho em " + std::to_string(resta) + "s, já na versão nova.", 17, C_TEXT2, W / 2, 372, 1);
        drawModalButton(500, 412, 280, "(A) REABRIR AGORA", true);
        return;
    }
    const char* phase = g_dlStatus.state == DownloadState::Verifying ? "Conferindo o arquivo..."
        : g_dlStatus.state == DownloadState::Installing ? "Instalando a versão nova..." : "Baixando atualização...";
    drawText(g_fontDisplay, phase, 32, C_TEXT, W / 2, 262, 1);
    if (!g_dlStatus.step.empty())
        drawText(g_fontBodyBold, g_dlStatus.step, 19, C_FOCUS, W / 2, 302, 1);
    double frac = g_dlStatus.total > 0 ? double(g_dlStatus.downloaded) / double(g_dlStatus.total) : 0;
    if (frac > 1) frac = 1;
    roundedRect(360, 330, 560, 28, 14, C_CARD, C_LINE, 1);
    if (frac > 0) roundedRect(364, 334, int(552 * frac), 20, 10, C_GREEN, C_GREEN, 0);
    char buf[128];
    snprintf(buf, sizeof(buf), "%.1f de %.1f MB  (%d%%)", g_dlStatus.downloaded / 1048576.0,
             g_dlStatus.total / 1048576.0, int(frac * 100));
    drawText(g_fontBody, buf, 18, C_TEXT2, W / 2, 392, 1);
    drawText(g_fontBody, "Não feche o jogo. O botão de baixo (B) cancela.", 15, C_MUTED, W / 2, 452, 1);
}
static void drawUpdateFailedModal() {
    drawModalShell(hex(0xEF4444));
    drawText(g_fontDisplay, "A atualização não deu certo", 32, C_TEXT, W / 2, 262, 1);
    drawText(g_fontBodyBold, g_updateFailStep, 19, C_FOCUS, W / 2, 306, 1);
    // ultima linha util do detalhe (passo/erro exatos), cortada p/ caber
    std::string last = g_updateFailDetail;
    size_t nl = last.find_last_not_of("\n");
    if (nl != std::string::npos) last = last.substr(0, nl + 1);
    size_t p = last.rfind('\n');
    if (p != std::string::npos) last = last.substr(p + 1);
    if (last.size() > 88) last = last.substr(0, 88);
    drawText(g_fontBody, last, 15, C_TEXT2, W / 2, 344, 1);
    drawText(g_fontBody, "Seu jogo atual continua intacto. O log já foi enviado sozinho.", 16, C_TEXT, W / 2, 382, 1);
    drawModalButton(330, 412, 300, "(A) ENVIAR LOG DE NOVO", true);
    drawModalButton(660, 412, 240, "(B) FECHAR", false);
}
static void drawUpdateModal() {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "Nova versão disponível", 34, C_TEXT, W / 2, 282, 1);
    drawText(g_fontBody, "A v" + g_remoteVersion + " chegou. Baixar agora?", 20, C_TEXT, W / 2, 336, 1);
    drawText(g_fontBody, "Baixa, instala e reabre sozinho na versão nova.", 16, C_TEXT2, W / 2, 370, 1);
    drawModalButton(370, 412, 240, "(A) SIM", true);
    drawModalButton(670, 412, 240, "(B) AGORA NÃO", false);
}
static void drawPendingModal() {
    drawModalShell(C_GREEN);
    if (g_installTimedOut && !g_installDone) {
        drawText(g_fontDisplay, "A instalação demorou demais", 32, C_FOCUS, W / 2, 282, 1);
        drawText(g_fontBody, "Seu jogo atual continua intacto.", 19, C_TEXT, W / 2, 336, 1);
        drawText(g_fontBody, "Veja Rede — diagnóstico ou tente abrir de novo.", 16, C_TEXT2, W / 2, 370, 1);
        drawModalButton(500, 412, 280, "(A) IR AO MENU", true);
        return;
    }
    drawText(g_fontDisplay, "Atualizado para v" + g_pendingVersion + "!", 34, C_GREEN, W / 2, 282, 1);
    drawText(g_fontBody, "Instalado no arquivo do seu atalho.", 19, C_TEXT, W / 2, 336, 1);
    drawText(g_fontBody, "O jogo reabre sozinho já na versão nova.", 17, C_TEXT2, W / 2, 370, 1);
    drawModalButton(500, 412, 280, "(A) REABRIR AGORA", true);
}
// ---------- fluxo da partida ----------
static void enterPhase() {
    using namespace game;
    g_phaseStart = elapsedSec(); g_botActed = false; g_botTimer = elapsedSec();
    g_gridFocus = g_game.leaderIndex >= 0 ? g_game.leaderIndex : 0;
    g_revealHold = 0.0; g_revealHoldLocked = true;
    g_missionRevealLastShown = 0;
    g_shuffleLastSound = -1;
    g_timerRem = double(timerSecondsForOption(g_timerOption));
    g_timerPaused = false;
    g_timerLastBeep = -1;
    g_historyOpen = false;
    if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
        // bots votam ja; humanos em fila secreta ou simultanea (multi-controle)
        for (auto& p : g_game.players) if (p.isBot) castVote(g_game, p.id, botVote(g_game, p.id, g_rng));
        g_voteQueue.clear();
        for (auto& p : g_game.players) if (!p.isBot && g_game.votes[p.id] < 0) g_voteQueue.push_back(p.id);
        g_voteCursor = 0; g_voteCurtain = true;
        if (g_voteQueue.empty() && allVotesCast(g_game)) resolveVote(g_game);
    }
    if (g_game.phase == Phase::MissionExecution) {
        int planned = 0;
        for (int id : g_game.missionQueue) {
            auto& p = g_game.players[id];
            if (p.isBot) {
                bool success = botMissionCard(g_game, id, g_rng, planned);
                if (!success) planned++;
                submitMissionCard(g_game, id, success);
            }
        }
        g_missionQueueUi.clear();
        for (int i = 0; i < int(g_game.missionQueue.size()); i++)
            if (!g_game.players[g_game.missionQueue[i]].isBot && g_game.missionCards[i] < 0)
                g_missionQueueUi.push_back(g_game.missionQueue[i]);
        g_missionCursorUi = 0; g_missionCurtain = true;
        g_missionSwapped = (g_rng() & 1) != 0;
        g_missionChoice = -1;
        if (g_missionQueueUi.empty() && allMissionCardsIn(g_game)) resolveMission(g_game, g_rng);
    }
    if (g_game.phase == Phase::Assassination) {
        g_sfx.play(Sfx::Sabotage);
        g_fx.shake(10.0, 0.35);
        g_vib.pulseAll(VibPattern::LongStrong);
    }
    if (g_game.phase == Phase::GameOver) {
        bool blue = g_game.winner == Faction::Resistance;
        g_sfx.play(blue ? Sfx::Victory : Sfx::Defeat);
        g_fx.burst(W / 2, 260, blue ? C_RES : C_SPY, 40);
        g_vib.pulseAll(blue ? VibPattern::Double : VibPattern::LongStrong);
    }
    autoSave();
}
static void afterPhaseChange(game::Phase before) {
    if (g_game.phase != before) enterPhase(); else autoSave();
}
static void botStep() {
    using namespace game;
    double now = elapsedSec();
    if (g_botActed || now - g_botTimer < 1.4) return;
    Phase ph = g_game.phase;
    if (ph == Phase::TeamProposal && g_game.players[g_game.leaderIndex].isBot) {
        auto team = botProposeTeam(g_game, g_game.leaderIndex, g_rng);
        g_game.proposedTeam.clear();
        for (int id : team) toggleTeamMember(g_game, id);
        g_botActed = true; g_botTimer = now; // mostra a equipe 1.4s, depois confirma
        autoSave();
    } else if (ph == Phase::TeamProposal && g_botActed) {
        // nao chega aqui (botActed tratado abaixo)
    }
    if (ph == Phase::Assassination && g_game.assassinId >= 0 && g_game.players[g_game.assassinId].isBot) {
        int target = botAssassinationTarget(g_game, g_game.assassinId, g_rng);
        if (target >= 0) {
            Phase before = g_game.phase;
            assassinate(g_game, target); g_botActed = true; clearSave(); afterPhaseChange(before);
        }
    }
}
// confirmacao tardia do lider bot (segundo tempo)
static void botConfirmStep() {
    using namespace game;
    if (g_game.phase == Phase::TeamProposal && g_botActed &&
        g_game.players[g_game.leaderIndex].isBot && elapsedSec() - g_botTimer > 1.6) {
        Phase before = g_game.phase;
        if (confirmTeam(g_game)) afterPhaseChange(before);
        g_botActed = false;
    }
}
static int gridCols() { int n = int(g_game.players.size()); return n <= 6 ? 3 : (n <= 8 ? 4 : 5); }
static void gridMove(u64 down) {
    int n = int(g_game.players.size()), cols = gridCols();
    if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) g_gridFocus = std::min(n - 1, g_gridFocus + 1);
    if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) g_gridFocus = std::max(0, g_gridFocus - 1);
    if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) g_gridFocus = std::min(n - 1, g_gridFocus + cols);
    if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) g_gridFocus = std::max(0, g_gridFocus - cols);
}
// votos simultaneos de TODOS os controles conectados (P1..P8 em multi / C1..C4 em duplas)
static void simultaneousInput(PadState* pads) {
    using namespace game;
    if (g_controlMode == 0) return;
    bool liveMulti = g_vib.connectedCount() >= 2;
    int startPad = liveMulti ? 0 : 1;
    for (int i = startPad; i < 8; i++) {
        u64 d = padGetButtonsDown(&pads[i]);
        if (!d) continue;
        if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
            if (g_controlMode == 1) {
                int seat = i;
                if (seat < int(g_game.players.size()) && !g_game.players[seat].isBot && g_game.votes[seat] < 0) {
                    if (d & HidNpadButton_A) { castVote(g_game, seat, true); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & HidNpadButton_B) { castVote(g_game, seat, false); vibrateForPlayer(seat, VibPattern::Short); }
                }
            } else {
                for (int half = 0; half < 2; half++) {
                    int seat = i * 2 + half;
                    if (seat >= int(g_game.players.size()) || g_game.players[seat].isBot || g_game.votes[seat] >= 0) continue;
                    u64 yes = half == 0 ? HidNpadButton_A : HidNpadButton_X;
                    u64 no = half == 0 ? HidNpadButton_B : HidNpadButton_Y;
                    if (d & yes) { castVote(g_game, seat, true); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & no) { castVote(g_game, seat, false); vibrateForPlayer(seat, VibPattern::Short); }
                }
            }
            // tira da fila quem ja votou pelo proprio controle
            while (g_voteCursor < int(g_voteQueue.size()) &&
                   g_game.votes[g_voteQueue[g_voteCursor]] >= 0) { g_voteCursor++; g_voteCurtain = true; }
            if (allVotesCast(g_game) && !g_game.voteBannerActive) {
                resolveVote(g_game);
                if (!g_game.lastVoteResult.approved) g_fx.shake(8.0, 0.25);
                autoSave();
            }
        }
    }
}

int main(int argc, char* argv[]) {
    g_bootTick = armGetSystemTick();
    g_rng.seed(unsigned(armGetSystemTick() ^ (armGetSystemTick() >> 32)));
    mkdir("sdmc:/switch/the-resistance", 0777);
    g_log = fopen("sdmc:/switch/the-resistance/diagnostico-nativo.log", "w");
    logLine(std::string("=== The Resistance NATIVO v") + kVersion + " ===");
    char buf[256];
    snprintf(buf, sizeof(buf), "memoria usada=%.1fMiB total=%.1fMiB appletType=%d",
             memUsedMiB(), memTotalMiB(), int(appletGetAppletType()));
    logLine(buf);
    g_argv0 = (argc > 0 && argv[0]) ? argv[0] : "";
    logLine(std::string("argv0=") + (g_argv0.empty() ? "?" : g_argv0));
    // v0.3.3 launcher A/B: principal le a chave e abre o slot ativo.
    if (updateLauncherChainload(g_argv0, argc > 1 && argv[1] ? argv[1] : "")) {
        logLine("launcher: abrindo slot ativo pela chave; saindo p/ chainload");
        if (g_log) fclose(g_log);
        return 0;
    }
    logLine(std::string("romfsInit rc=") + std::to_string(unsigned(romfsInit())));
    updateNetEarlyInit();
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    PadState pads[8];
    padInitialize(&pads[0], HidNpadIdType_No1, HidNpadIdType_Handheld);
    for (int i = 1; i < 8; i++) padInitialize(&pads[i], HidNpadIdType(i));
    PadState& pad = pads[0];
    loadConfig();
    g_vib.init(g_rumble);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { logLine(std::string("SDL_Init FALHOU: ") + SDL_GetError()); return 1; }
    g_sfx.init();
    // v0.3.6: Modo Dock (TV 1080p) + Portatil (720p) perfeitos com escala logica 1280x720 nitida
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Window* win = SDL_CreateWindow("The Resistance", 0, 0, W, H, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!win) return 1;
    g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!g_ren) { logLine(std::string("renderer FALHOU: ") + SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(g_ren, W, H);
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
    drawBackdrop(); SDL_RenderPresent(g_ren);
    bool f1 = g_fontDisplay.load("romfs:/fonts/display.ttf");
    bool f2 = g_fontBody.load("romfs:/fonts/body.ttf");
    bool f3 = g_fontBodyBold.load("romfs:/fonts/body-bold.ttf");
    snprintf(buf, sizeof(buf), "fontes display=%d body=%d bold=%d", f1, f2, f3);
    logLine(buf);
    { FILE* sf = fopen(kSavePath, "rb"); if (sf) { g_hasSave = true; fclose(sf); } }
    updateCleanupLegacy(g_argv0);
    if (updateRolledBack()) { g_pendingModal = true; g_pendingVersion = "anterior (a nova falhava ao abrir)"; }
    if (updateHasPending()) {
        g_installing = true; g_installStart = elapsedSec();
        pthread_t th;
        if (pthread_create(&th, nullptr, installThread, nullptr) == 0) pthread_detach(th);
        else { g_installDone = true; g_installOk = false; g_installTimedOut = true; }
    }
    bool updateStarted = false, running = true, bootOkMarked = false;
    long frames = 0;
    double lastFrameSec = elapsedSec();
    double lastHeartbeat = 0, fpsWindowStart = elapsedSec(); long fpsWindowFrames = 0; double fps = 0;

    while (appletMainLoop() && running) {
        u64 touchDown = 0;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_FINGERDOWN) {
                int tx = int(ev.tfinger.x * W);
                int ty = int(ev.tfinger.y * H);
                for (int i = int(g_hits.size()) - 1; i >= 0; i--) {
                    const auto& hb = g_hits[i];
                    if (tx >= hb.x && tx <= hb.x + hb.w && ty >= hb.y && ty <= hb.y + hb.h) {
                        if (hb.kind == HIT_BLOCK) break;
                        if (hb.kind == HIT_TITLE_ITEM) { g_titleFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_RULES_TAB) { g_rulesTab = hb.arg; }
                        else if (hb.kind == HIT_CONFIG_ITEM) { g_configFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_SETUP_ITEM) { g_setupFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_GRID_CARD) { g_gridFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_PAUSE_ITEM) { g_pauseFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_MODAL_A) { touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_MODAL_B) { touchDown |= HidNpadButton_B; }
                        else if (hb.kind == HIT_BACK) { touchDown |= HidNpadButton_B; }
                        else if (hb.kind == HIT_ADVANCE) { touchDown |= HidNpadButton_Plus; }
                        else if (hb.kind == HIT_HISTORY) { touchDown |= HidNpadButton_Y; }
                        break;
                    }
                }
            }
        }
        double nowSec = elapsedSec();
        double dt = std::min(0.05, std::max(0.0, nowSec - lastFrameSec));
        lastFrameSec = nowSec;
        g_fx.update(dt);

        for (int i = 0; i < 8; i++) padUpdate(&pads[i]);
        g_vib.update();
        u64 down = padGetButtonsDown(&pad) | touchDown;
        u64 held = padGetButtons(&pad);
        if (down) g_clicks++;
        using namespace game;

        if (!bootOkMarked && !g_installing && frames > 30) { updateBootOk(); bootOkMarked = true; }
        if (g_installing) {
            // sem entrada durante a instalacao
        } else if (g_pendingModal) {
            if (down & HidNpadButton_A) {
                if (g_installTimedOut && !g_installDone) { g_pendingModal = false; g_installTimedOut = false; }
                else { updateRelaunchInstalled(); running = false; }
            }
        } else if (g_updateFailed) {
            if (down & HidNpadButton_A) { updateSendInstallLog(); toast("Log enviado. Obrigado!", 4); g_updateFailed = false; }
            else if (down & HidNpadButton_B) g_updateFailed = false;
        } else if (g_downloading) {
            if (g_updateDone) { if (down & HidNpadButton_A) { updateRelaunchInstalled(); running = false; } }
            else if (down & HidNpadButton_B) updateDownloadCancel();
        } else if (g_updateModal) {
            if (down & HidNpadButton_A) {
                g_updateModal = false; g_updateAnswered = true;
                if (updateDownloadStart(g_updateInfo, g_argv0)) { g_downloading = true; g_updateDone = false; }
                else toast("Não consegui começar a atualização. O jogo segue normal.", 5);
            } else if (down & HidNpadButton_B) { g_updateModal = false; g_updateAnswered = true; }
        } else if (g_historyOpen) {
            int totalPages = std::max(1, (int(g_game.history.size()) + 6) / 7);
            if (down & (HidNpadButton_B | HidNpadButton_Y)) g_historyOpen = false;
            else if (down & (HidNpadButton_L | HidNpadButton_Left)) g_historyPage = std::max(0, g_historyPage - 1);
            else if (down & (HidNpadButton_R | HidNpadButton_Right)) g_historyPage = std::min(totalPages - 1, g_historyPage + 1);
        } else if (g_paused) {
            if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) g_pauseFocus = (g_pauseFocus + 1) % 3;
            if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) g_pauseFocus = (g_pauseFocus + 2) % 3;
            if (down & (HidNpadButton_B | HidNpadButton_Minus)) g_paused = false;
            if (down & HidNpadButton_A) {
                if (g_pauseFocus == 0) g_paused = false;
                else if (g_pauseFocus == 1) { g_paused = false; g_screen = SCR_RULES; }
                else { autoSave(); g_paused = false; g_screen = SCR_TITLE; }
            }
        } else if (g_screen == SCR_TITLE) {
            auto items = homeItems();
            if (down & (HidNpadButton_Down | HidNpadButton_Right | HidNpadButton_StickLDown)) {
                g_titleFocus = std::min(int(items.size()) - 1, g_titleFocus + 1);
                g_sfx.play(Sfx::Move);
            }
            if (down & (HidNpadButton_Up | HidNpadButton_Left | HidNpadButton_StickLUp)) {
                g_titleFocus = std::max(0, g_titleFocus - 1);
                g_sfx.play(Sfx::Move);
            }
            if (down & HidNpadButton_Plus) running = false;
            if (down & HidNpadButton_A) {
                g_sfx.play(Sfx::Confirm);
                int act = items[std::min(g_titleFocus, int(items.size()) - 1)].action;
                if (act == 0) { g_screen = SCR_SETUP; g_setupFocus = 0; }
                else if (act == 1) { g_screen = SCR_RULES; g_rulesTab = 0; }
                else if (act == 6) { g_screen = SCR_RULES; g_rulesTab = 3; }
                else if (act == 2) { g_updateAnswered = false; updateCheckForce(); toast("Verificando atualização agora..."); }
                else if (act == 3) g_screen = SCR_NET;
                else if (act == 5) {
                    if (loadSave()) { g_screen = SCR_GAME; g_revealShown = false; g_nightActive = false; enterPhase(); }
                    else { toast("A partida salva não abriu. Comece uma nova."); clearSave(); }
                }
                else running = false;
            }
        } else if (g_screen == SCR_RULES) {
            if (down & HidNpadButton_R) { g_rulesTab = (g_rulesTab + 1) % 4; g_sfx.play(Sfx::Move); }
            if (down & HidNpadButton_L) { g_rulesTab = (g_rulesTab + 3) % 4; g_sfx.play(Sfx::Move); }
            if (down & HidNpadButton_B) {
                g_sfx.play(Sfx::Back);
                g_screen = g_hasGame && g_game.phase != Phase::GameOver ? SCR_GAME : SCR_TITLE;
            }
            if (g_rulesTab == 3) {
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_configFocus = (g_configFocus + 1) % 6; g_sfx.play(Sfx::Move); }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_configFocus = (g_configFocus + 5) % 6; g_sfx.play(Sfx::Move); }
                if (down & HidNpadButton_A) {
                    g_sfx.play(Sfx::Confirm);
                    if (g_configFocus == 0) { g_rumble = !g_rumble; g_vib.onToggleChanged(g_rumble); saveConfig(); }
                    else if (g_configFocus == 1) { g_controlMode = (g_controlMode + 1) % 3; saveConfig(); }
                    else if (g_configFocus == 2) {
                        g_themeIdx = (g_themeIdx + 1) % 4;
                        applyTheme(g_themeIdx);
                        saveConfig();
                        toast(std::string("Tema aplicado: ") + kThemeNames[g_themeIdx], 3);
                    } else if (g_configFocus == 3) {
                        g_timerOption = (g_timerOption + 1) % 4;
                        g_timerRem = double(timerSecondsForOption(g_timerOption));
                        g_timerPaused = false;
                        saveConfig();
                        toast(std::string("Cronômetro de debate: ") + kTimerLabels[g_timerOption], 3);
                    } else if (g_configFocus == 4) {
                        if (!g_rumble) toast("A vibração está desligada nas configurações.");
                        else { g_vib.pulse(0, VibPattern::DemoAll); toast("Sentindo os 3 sinais: curto (azul) -> forte (vermelho) -> 2 pulsos (especial)!", 5); }
                    } else { clearSave(); toast("Partida salva apagada."); }
                }
            }
        } else if (g_screen == SCR_SETUP) {
            int cols = g_setupFocus < 18 ? 6 : 3;
            int prevF = g_setupFocus;
            if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) g_setupFocus = std::min(23, g_setupFocus + 1);
            if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) g_setupFocus = std::max(0, g_setupFocus - 1);
            if (down & (HidNpadButton_Down | HidNpadButton_StickLDown))
                g_setupFocus = std::min(23, g_setupFocus + (g_setupFocus < 12 ? 6 : (g_setupFocus < 18 ? 3 : 3)));
            if (down & (HidNpadButton_Up | HidNpadButton_StickLUp))
                g_setupFocus = std::max(0, g_setupFocus - (g_setupFocus >= 18 ? 3 : 6));
            if (g_setupFocus != prevF) g_sfx.play(Sfx::Move);
            (void)cols;
            if (down & HidNpadButton_B) { g_sfx.play(Sfx::Back); g_screen = SCR_TITLE; }
            if ((down & HidNpadButton_X) && g_setupFocus < 18 && g_sel[g_setupFocus]) {
                g_botFlag[g_setupFocus] = !g_botFlag[g_setupFocus];
                g_sfx.play(Sfx::Confirm);
            }
            if (down & HidNpadButton_A) {
                g_sfx.play(Sfx::Confirm);
                int f = g_setupFocus;
                if (f < 18) {
                    if (g_sel[f] && selectedCount() <= 5) toast("Precisa de pelo menos 5 jogadores.");
                    else if (!g_sel[f] && selectedCount() >= 10) toast("No máximo 10 jogadores.");
                    else g_sel[f] = !g_sel[f];
                } else if (f == 18) g_setupMode = g_setupMode == Mode::Complete ? Mode::Classic : Mode::Complete;
                else if (f >= 19 && f <= 22) {
                    if (g_setupMode == Mode::Classic) toast("Papéis especiais são do modo Completo.");
                    else {
                        bool* flags[4] = {&g_setupOpts.bodyguard, &g_setupOpts.falseCommander,
                                          &g_setupOpts.deepCover, &g_setupOpts.blindSpy};
                        *flags[f - 19] = !*flags[f - 19];
                        auto rec = reconcileRoleOptions(selectedCount(), g_setupMode, g_setupOpts);
                        g_setupOpts = rec.options;
                        if (!rec.warnings.empty()) toast(rec.warnings[0], 5);
                    }
                } else if (f == 23) {
                    if (selectedCount() < 5 || selectedCount() > 10) toast("Escolha de 5 a 10 jogadores.");
                    else startNewMatch();
                }
            }
        } else if (g_screen == SCR_NET) {
            if (down & HidNpadButton_B) { g_sfx.play(Sfx::Back); g_screen = SCR_TITLE; }
        } else if (g_screen == SCR_GAME) {
            bool secretOpen = (g_game.phase == Phase::RoleReveal && g_revealShown) ||
                              (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive && !g_voteCurtain && !(g_controlMode > 0 && g_vib.connectedCount() >= 2)) ||
                              (g_game.phase == Phase::MissionExecution && !g_missionCurtain);
            if (!secretOpen && (down & HidNpadButton_Minus)) { g_sfx.play(Sfx::Back); g_paused = true; g_pauseFocus = 0; autoSave(); }
            else if (!secretOpen && g_game.phase != Phase::RoleReveal && !g_nightActive && (down & HidNpadButton_Y)) {
                g_sfx.play(Sfx::Confirm);
                g_historyOpen = true;
                g_historyPage = std::max(0, (int(g_game.history.size()) - 1) / 7);
            } else {
                simultaneousInput(pads);
                botStep(); botConfirmStep();
                Phase ph = g_game.phase;
                if (g_nightActive) {
                    if (down & HidNpadButton_A) {
                        g_sfx.play(Sfx::Confirm);
                        g_nightStep++;
                        if (g_nightStep >= int(g_nightSteps.size())) {
                            g_nightActive = false;
                            enterPhase();
                        }
                    }
                } else if (ph == Phase::RoleReveal) {
                    int seat = g_game.revealQueue[g_game.revealCursor];
                    if (!g_revealShown) {
                        if (!(held & HidNpadButton_A)) {
                            g_revealHoldLocked = false;
                            g_revealHold = 0.0;
                        } else if (!g_revealHoldLocked) {
                            g_revealHold += dt;
                            if (g_revealHold >= 0.65) {
                                g_revealShown = true;
                                g_revealHold = 0.0;
                                g_revealHoldLocked = true;
                                g_sfx.play(Sfx::RevealCard);
                                if (g_revealVibratedFor != seat) {
                                    g_revealVibratedFor = seat;
                                    vibrateForPlayer(seat, patternForRole(g_game.players[seat].role));
                                }
                            }
                        }
                    } else if (down & HidNpadButton_A) {
                        g_sfx.play(Sfx::Confirm);
                        g_revealShown = false;
                        g_revealHold = 0.0;
                        g_revealHoldLocked = true;
                        Phase before = ph;
                        confirmRevealSeen(g_game);
                        if (g_game.phase != before) {
                            // ritual olhos fechados antes da primeira equipe
                            g_nightSteps = nightNarrationSteps(g_game.mode, g_game.roleOptions);
                            g_nightStep = 0; g_nightActive = true; autoSave();
                        } else autoSave();
                    }
                } else if (ph == Phase::TeamProposal) {
                    if (g_timerOption > 0 && !g_timerPaused && g_timerRem > 0.0) {
                        g_timerRem = std::max(0.0, g_timerRem - dt);
                        int remSec = int(ceil(g_timerRem));
                        if (remSec <= 10 && remSec > 0 && remSec != g_timerLastBeep) {
                            g_timerLastBeep = remSec;
                            g_sfx.play(Sfx::Tick);
                        } else if (remSec == 0 && g_timerLastBeep != 0) {
                            g_timerLastBeep = 0;
                            g_sfx.play(Sfx::Sabotage);
                            g_vib.pulseAll(VibPattern::Double);
                        }
                    }
                    if (!g_game.players[g_game.leaderIndex].isBot) {
                        int prevG = g_gridFocus;
                        gridMove(down);
                        if (g_gridFocus != prevG) g_sfx.play(Sfx::Move);
                        if (g_timerOption > 0 && (down & HidNpadButton_X)) {
                            g_timerPaused = !g_timerPaused;
                            g_sfx.play(Sfx::Confirm);
                        }
                        if (down & HidNpadButton_A) {
                            if (toggleTeamMember(g_game, g_gridFocus)) {
                                bool nowIn = std::find(g_game.proposedTeam.begin(), g_game.proposedTeam.end(), g_gridFocus) != g_game.proposedTeam.end();
                                g_sfx.play(nowIn ? Sfx::Convoke : Sfx::Back);
                                int cols = gridCols();
                                int gw = (1152 - (cols - 1) * 16) / cols;
                                int cx = 64 + (g_gridFocus % cols) * (gw + 16) + gw / 2;
                                int cy = 192 + (g_gridFocus / cols) * (198 + 18) + 99;
                                g_fx.pulse(cx, cy, nowIn ? C_RES : C_MUTED, 95, 0.36);
                                // Vibra individualmente o controle do primo convocado!
                                if (g_controlMode > 0) vibrateForPlayer(g_gridFocus, VibPattern::Short);
                                else g_vib.pulse(0, VibPattern::Short);
                            }
                            autoSave();
                        }
                        if (down & HidNpadButton_Plus) {
                            Phase before = ph;
                            if (confirmTeam(g_game)) { g_sfx.play(Sfx::Confirm); afterPhaseChange(before); }
                            else { g_sfx.play(Sfx::Back); toast("A equipe ainda não está cheia."); }
                        }
                    }
                } else if (ph == Phase::TeamVote) {
                    if (g_game.voteBannerActive) {
                        if (down & HidNpadButton_A) {
                            g_sfx.play(Sfx::Confirm);
                            Phase before = ph;
                            finishVoteBanner(g_game);
                            if (g_game.phase == Phase::GameOver) clearSave();
                            afterPhaseChange(before);
                        }
                    } else if (!(g_controlMode > 0 && g_vib.connectedCount() >= 2) && g_voteCursor < int(g_voteQueue.size())) {
                        int seat = g_voteQueue[g_voteCursor];
                        if (g_voteCurtain) { if (down & HidNpadButton_A) { g_sfx.play(Sfx::Confirm); g_voteCurtain = false; } }
                        else if (down & (HidNpadButton_A | HidNpadButton_B)) {
                            castVote(g_game, seat, (down & HidNpadButton_A) != 0);
                            g_sfx.play(Sfx::Confirm);
                            vibrateForPlayer(seat, VibPattern::Short);
                            g_voteCursor++; g_voteCurtain = true;
                            while (g_voteCursor < int(g_voteQueue.size()) &&
                                   g_game.votes[g_voteQueue[g_voteCursor]] >= 0) g_voteCursor++;
                            if (allVotesCast(g_game)) {
                                resolveVote(g_game);
                                if (!g_game.lastVoteResult.approved) { g_sfx.play(Sfx::Sabotage); g_fx.shake(8.0, 0.25); }
                                else g_sfx.play(Sfx::Success);
                            }
                            autoSave();
                        }
                    }
                } else if (ph == Phase::MissionExecution) {
                    if (g_missionCursorUi < int(g_missionQueueUi.size())) {
                        int seat = g_missionQueueUi[g_missionCursorUi];
                        if (g_missionCurtain) {
                            if (down & HidNpadButton_A) {
                                g_sfx.play(Sfx::Confirm);
                                g_missionCurtain = false;
                                g_missionSwapped = (g_rng() & 1) != 0;
                                g_missionChoice = -1;
                            }
                        } else {
                            if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) { g_missionChoice = 0; g_sfx.play(Sfx::Move); }
                            else if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) { g_missionChoice = 1; g_sfx.play(Sfx::Move); }
                            else if ((down & HidNpadButton_A) && g_missionChoice >= 0) {
                                bool leftIsSuccess = !g_missionSwapped;
                                bool success = (g_missionChoice == 0) ? leftIsSuccess : !leftIsSuccess;
                                if (!success && g_game.players[seat].faction == Faction::Resistance) {
                                    g_sfx.play(Sfx::Back);
                                    toast("Protocolo bloqueado: time azul só envia SUCESSO.");
                                } else {
                                    submitMissionCard(g_game, seat, success);
                                    g_sfx.play(Sfx::Confirm);
                                    vibrateForPlayer(seat, VibPattern::Short);
                                    g_missionCursorUi++; g_missionCurtain = true; g_missionChoice = -1;
                                    if (allMissionCardsIn(g_game)) {
                                        resolveMission(g_game, g_rng);
                                        g_phaseStart = elapsedSec();
                                        g_missionRevealLastShown = 0;
                                        g_shuffleLastSound = -1;
                                    }
                                    autoSave();
                                }
                            }
                        }
                    }
                } else if (ph == Phase::MissionReveal) {
                    int nCards = int(g_game.missionRevealCards.size());
                    if ((down & HidNpadButton_A) && g_missionRevealLastShown >= nCards) {
                        g_sfx.play(Sfx::Confirm);
                        Phase before = ph;
                        finishMissionReveal(g_game);
                        if (g_game.phase == Phase::GameOver) clearSave();
                        afterPhaseChange(before);
                    }
                } else if (ph == Phase::Assassination) {
                    if (g_game.assassinId >= 0 && !g_game.players[g_game.assassinId].isBot) {
                        int prevG = g_gridFocus;
                        gridMove(down);
                        if (g_gridFocus != prevG) g_sfx.play(Sfx::Move);
                        if (down & HidNpadButton_A) {
                            Phase before = ph;
                            if (g_gridFocus == g_game.assassinId) { g_sfx.play(Sfx::Back); toast("Você não pode atirar em si mesmo."); }
                            else if (assassinate(g_game, g_gridFocus)) { clearSave(); afterPhaseChange(before); }
                            else { g_sfx.play(Sfx::Back); toast("Esse alvo não vale. Escolha alguém do time azul... se souber quem é."); }
                        }
                    }
                } else if (ph == Phase::GameOver) {
                    if (down & HidNpadButton_A) { // revanche, mesmo elenco
                        g_sfx.play(Sfx::Confirm);
                        std::vector<int> fam; std::vector<bool> bots;
                        for (auto& p : g_game.players) { fam.push_back(p.familyId); bots.push_back(p.isBot); }
                        Mode m = g_game.mode; RoleOptions o = g_game.roleOptions;
                        g_game = GameState(); g_game.mode = m; g_game.roleOptions = o;
                        g_game.players = makePlayers(fam, bots);
                        if (startMatch(g_game, g_rng)) {
                            g_revealShown = false; g_revealVibratedFor = -1; g_nightActive = false;
                            g_revealHold = 0.0; g_revealHoldLocked = true;
                            g_phaseStart = elapsedSec(); autoSave();
                        }
                    }
                    if (down & HidNpadButton_B) { g_sfx.play(Sfx::Back); g_screen = SCR_TITLE; g_hasGame = false; }
                }
            }
        }

        g_hits.clear();
        drawBackdrop();
        double t = elapsedSec();
        if (g_screen == SCR_TITLE) drawTitle(t);
        else if (g_screen == SCR_RULES) drawRules();
        else if (g_screen == SCR_SETUP) drawSetup();
        else if (g_screen == SCR_NET) drawNet();
        else drawGame(t);
        g_fx.render();
        if (g_historyOpen) drawHistoryOverlay();
        if (g_paused) drawPause();
        if (g_installing) drawInstalling(t);
        else if (g_pendingModal) drawPendingModal();
        else if (g_updateFailed) drawUpdateFailedModal();
        else if (g_downloading) drawDownloadModal();
        else if (g_updateModal) drawUpdateModal();
        if (!g_toast.empty() && t < g_toastUntil) {
            int tw = std::min(textWidth(g_fontBodyBold, g_toast, 18) + 52, 1100);
            roundedRect((W - tw) / 2, 596, tw, 44, 12, hex(0x14532D), C_GREEN, 2);
            drawText(g_fontBodyBold, g_toast, 18, hex(0xDCFCE7), W / 2, 619, 1);
        }
        SDL_RenderPresent(g_ren);
        frames++; fpsWindowFrames++;

        if (g_installing && g_installDone) {
            g_installing = false;
            if (g_installOk) { g_pendingModal = true; g_pendingVersion = g_installVersion; g_installStart = t; }
            else toast("A atualização não instalou. Seu jogo segue normal.", 6);
        } else if (g_installing && t - g_installStart > 25.0) {
            g_installing = false; g_installTimedOut = true; g_pendingModal = true;
        }
        if (g_pendingModal && g_installDone && g_installOk && t - g_installStart >= 3.0) {
            updateRelaunchInstalled(); running = false;
        }
        if (!updateStarted && frames >= 300) { updateStarted = true; updateCheckStart(); }
        UpdateResult ur;
        if (updateCheckPoll(ur)) {
            logLine(std::string("atualizacao: resultado ") + (ur.hasUpdate ? "(OFERECER)" : "(sem oferta)"));
            if (ur.hasUpdate && !g_updateAnswered && g_screen == SCR_TITLE) {
                g_remoteVersion = ur.remoteVersion; g_updateInfo = ur; g_updateModal = true;
            }
        }
        if (g_downloading && !g_updateDone) {
            DownloadStatus ds = updateDownloadPoll();
            g_dlStatus = ds;
            if (ds.state == DownloadState::Done) { g_updateDone = true; g_updateDoneAt = elapsedSec(); }
            else if (ds.state == DownloadState::Failed || ds.state == DownloadState::Cancelled) {
                g_downloading = false;
                if (ds.state == DownloadState::Cancelled)
                    toast("Download cancelado. O jogo segue na versão atual.", 6);
                else {
                    g_updateFailStep = ds.step; g_updateFailDetail = ds.detail;
                    g_updateFailed = true; // tela com passo/erro + enviar log
                }
            }
        }
        if (g_downloading && g_updateDone && elapsedSec() - g_updateDoneAt >= 3.0) { updateRelaunchInstalled(); running = false; }
        if (t - fpsWindowStart >= 1.0) { fps = fpsWindowFrames / (t - fpsWindowStart); fpsWindowStart = t; fpsWindowFrames = 0; }
        if (t - lastHeartbeat >= 5.0) {
            lastHeartbeat = t;
            snprintf(buf, sizeof(buf), "heartbeat cliques=%ld mem=%.1fMiB fps=%.0f tela=%d fase=%d",
                     g_clicks, memUsedMiB(), fps, int(g_screen), g_hasGame ? int(g_game.phase) : -1);
            logLine(buf);
        }
    }
    snprintf(buf, sizeof(buf), "saindo: cliques=%ld mem=%.1fMiB tempo=%.0fs", g_clicks, memUsedMiB(), elapsedSec());
    logLine(buf);
    g_vib.shutdown();
    g_sfx.shutdown();
    updateNetShutdown();
    if (g_log) fclose(g_log);
    SDL_DestroyRenderer(g_ren); SDL_DestroyWindow(win); SDL_Quit(); romfsExit();
    return 0;
}
