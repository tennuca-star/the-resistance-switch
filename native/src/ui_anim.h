// ui_anim.h — Animações e efeitos (anel de segurar, brilho de foco, partículas FX)
// Componente compartilhado (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
#pragma once

static inline void drawHoldRing(int cx, int cy, int r, double progress, Color accent,
                                const char* letter = "A") {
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
    drawText(g_fontDisplay, letter, 36, clamped > 0.05 ? accent : C_TEXT, cx + g_shakeOx, cy + 1 + g_shakeOy, 1);
}

// Sombra padrão do card (a mesma em todas as telas; foco usa focusGlow).
static inline void drawCardShadow(int x, int y, int w, int h, int radius,
                                  int alpha = 120, int dy = 8) {
    if (alpha <= 0) return;
    roundedRect(x + 2, y + dy, w, h, radius, {0, 0, 0, Uint8(alpha)}, {0, 0, 0, 0}, 0);
}

static inline void focusGlow(int x, int y, int w, int h, int r,
                             Color accent = hex(UiTheme::HEX_ID_SELECIONANDO), double t = 0.0) {
    // Foco Figma oficial ("selecionando" #F6D588, raio externo r+5):
    // sombra profunda + aura respirando suave a 60fps + anel externo contínuo arredondado.
    // Sem barra amarela feia e sem cantoneiras soltas.
    double pulse = 0.5 + 0.5 * std::sin(t * 4.2);
    drawCardShadow(x, y, w, h, r, 165, 11);
    Color outerAura = accent; outerAura.a = Uint8(36 + int(34 * pulse));
    roundedRect(x - 7, y - 7, w + 14, h + 14, r + 7, outerAura, outerAura, 0);
    Color midAura = accent; midAura.a = Uint8(88 + int(56 * pulse));
    roundedRect(x - 4, y - 4, w + 8, h + 8, r + 4, midAura, midAura, 0);
}

// Estado de animação do placar estilo transmissão de futebol (pop ao pontuar).
static inline double g_scorePopAt = -10.0;
static inline int g_scorePopSide = 0; // 1 = Resistência, 2 = Espiões
static inline void triggerScorePop(double t, int side) { g_scorePopAt = t; g_scorePopSide = side; }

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

// ============================================================================
// v0.13.0 — Transições de tela + intersticiais (respiro entre momentos)
// Princípio 3m/não-leitor: momento importante = ícone gigante + UMA palavra
// curta + cor. Sem frasezinha. Fluido (ease), pulável, nunca revela segredo:
// o intersticial só diz QUAL momento vem, nunca resultado/papel/voto.
// ============================================================================

// Curvas suaves (0..1 -> 0..1). Entrada rápida e pouso macio = sensação fluida.
static inline double easeOutCubic(double p) {
    p = std::max(0.0, std::min(1.0, p));
    double q = 1.0 - p;
    return 1.0 - q * q * q;
}
static inline double easeInOutCubic(double p) {
    p = std::max(0.0, std::min(1.0, p));
    return p < 0.5 ? 4.0 * p * p * p : 1.0 - std::pow(-2.0 * p + 2.0, 3.0) / 2.0;
}
// Pulso de respiração 0..1 (foco/estado "sua vez"), período ~1,6s.
static inline double animPulse(double t) {
    return 0.5 + 0.5 * std::sin(t * 3.927);
}

// --- Transição de tela: véu escuro que fecha/abre (fade) + faixa de cor ---
// Ao trocar de tela/fase, start() fecha rápido (0,16s) e abre macio (0,30s).
// O desenho da tela nova acontece por baixo; só o véu é desenhado por cima.
struct ScreenTransition {
    double age = 1e9;              // >= dur = inativa
    static constexpr double kClose = 0.16;
    static constexpr double kOpen = 0.30;
    Color accent = C_FOCUS;
    void start(Color acc = C_FOCUS) { age = 0.0; accent = acc; }
    bool active() const { return age < kClose + kOpen; }
    void update(double dt) { age += dt; }
    // 0 = tela visível, 1 = véu fechado
    double cover() const {
        if (age < kClose) return easeInOutCubic(age / kClose);
        if (age < kClose + kOpen) return 1.0 - easeOutCubic((age - kClose) / kOpen);
        return 0.0;
    }
    void render() const {
        double c = cover();
        if (c <= 0.01) return;
        setColor({5, 8, 14, Uint8(255 * c)});
        SDL_Rect full{0, 0, W, H};
        SDL_RenderFillRect(g_ren, &full);
        // Faixa de cor varrendo no meio do véu (assinatura da transição).
        int barW = int(W * easeOutCubic(c));
        Color a = accent; a.a = Uint8(220 * c);
        setColor(a);
        SDL_Rect bar{(W - barW) / 2, H / 2 - 3, barW, 6};
        SDL_RenderFillRect(g_ren, &bar);
    }
};
static ScreenTransition g_transition;

// --- Intersticial: respiro animado antes de momento importante ---
// Ícone gigante entra escalando, palavra curta sobe, segura, sai em fade.
// Duração total 1,5s; qualquer botão de confirmar pula (quem chama consome).
struct Interstitial {
    bool on = false;
    double age = 0.0;
    double kDur = 1.5; // vem do conteúdo (inter_duracao_ms)
    std::string icon;    // sprite v16_*
    std::string word;    // UMA palavra curta (ex.: "VOTAÇÃO")
    std::string sub;     // opcional, curtíssimo (ex.: "Aprovar ou rejeitar?")
    Color accent = C_FOCUS;
    void show(const std::string& ico, const std::string& w,
              const std::string& s, Color acc) {
        on = true; age = 0.0; icon = ico; word = w; sub = s; accent = acc;
        kDur = g_content.interDuracaoMs / 1000.0;
    }
    void skip() { on = false; }
    bool active() const { return on && age < kDur; }
    void update(double dt) {
        if (!on) return;
        age += dt;
        if (age >= kDur) on = false;
    }
    void render() const {
        if (!active()) return;
        double in = easeOutCubic(age / 0.38);                    // entrada
        double out = age > kDur - 0.30 ? 1.0 - easeInOutCubic((age - (kDur - 0.30)) / 0.30) : 1.0;
        double a = std::min(in, out);
        // Fundo: véu escuro quase total + brilho da cor do momento no centro.
        setColor({5, 8, 14, Uint8(242 * a)});
        SDL_Rect full{0, 0, W, H};
        SDL_RenderFillRect(g_ren, &full);
        Color glow = accent; glow.a = Uint8(46 * a);
        fillCircle(W / 2, 300, int(210 * in), glow);
        Color glow2 = accent; glow2.a = Uint8(30 * a);
        fillCircle(W / 2, 300, int(300 * in), glow2);
        // Ícone gigante escalando (vetor->PNG grande, nítido 720/1080).
        int icoSz = int(150 * (0.72 + 0.28 * in));
        Color tint = accent; tint.a = Uint8(255 * a);
        drawSpriteTinted(icon, W / 2 - icoSz / 2, 300 - icoSz / 2 - int(14 * (1.0 - in)),
                         icoSz, icoSz, tint, Uint8(255 * a));
        // Palavra protagonista sobe pousando.
        int wordY = 452 + int(26 * (1.0 - in));
        Color wc = C_TEXT; wc.a = Uint8(255 * a);
        drawText(g_fontDisp800, word, g_content.interPalavraPx, wc, W / 2, wordY, 1);
        // Régua de cor sob a palavra, crescendo do centro.
        int ruleW = int(300 * in);
        Color rc = accent; rc.a = Uint8(255 * a);
        roundedRect(W / 2 - ruleW / 2, wordY + 52, ruleW, 8, 4, rc, rc, 0);
        if (!sub.empty()) {
            Color sc = C_TEXT2; sc.a = Uint8(255 * a);
            drawText(g_fontUi700, sub, 26, sc, W / 2, wordY + 96, 1);
        }
    }
};
static Interstitial g_interstitial;
