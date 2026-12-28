// vibration.h — Motor de HD Rumble (libnx hid) para até 8 controles + Handheld.
// Suporta Joy-Con (par, deitado sozinho ou no portátil), Pro Controller e
// controles Xbox (via MissionControl). Cada slot Npad é uma pessoa nos
// modos 2 (duplas deitadas) e 3 (multi); ver docs/CONTROLES.md.
//   - Click: micro-pulso tátil (32ms) em movimento/confirmação do anfitrião.
//   - Neutral: 1 pulso curto IGUAL para todo mundo. É o retorno de revelar/
//     rever papel e de votar/enviar carta em segredo (aprovar e rejeitar,
//     sucesso e sabotar: mesmo som, mesma vibração — anti-entrega).
//     NUNCA codificar facção/papel na vibração.
//   - Short: 1 pulso curto (avisos públicos).
//   - Double: 2 pulsos médios (avisos públicos, ex.: convocados da missão).
//   - TripleSpy: 3 pulsos fortes — só em evento público já revelado
//     (ex.: fim de jogo), nunca ao mostrar um papel secreto.
//   - LongStrong: pulso longo forte = sabotagem revelada / alerta público.
#pragma once
#include <switch.h>

enum class VibPattern { Click, Neutral, Short, Double, TripleSpy, LongStrong, DemoAll };

struct Vibration {
    bool enabled = true;
    bool ready = false;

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

    bool isSlotConnected(int slot) const {
        if (slot < 0 || slot > 8) return false;
        return slots[slot].ok;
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
            if (cur != sl.sentSeg) {
                sl.sentSeg = cur;
                send(sl, cur >= 0 ? sl.segs[cur].v : stopValue(), sl.side);
            }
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
        HidVibrationDeviceHandle handles[2]{};
        int count = 0; u32 style = 0; bool ok = false;
        Seg segs[10]; int segCount = 0; int sentSeg = -2; int side = -1;
    };
    Slot slots[9];
    u64 lastRefreshMs = 0;

    static u64 nowMs() { return armTicksToNs(armGetSystemTick()) / 1000000ULL; }
    static HidVibrationValue stopValue() { return {0.0f, 160.0f, 0.0f, 320.0f}; }
    static HidVibrationValue value(float amp) { return {amp, 160.0f, amp * 0.72f, 320.0f}; }
    static HidNpadIdType idOf(int slot) { return slot == 8 ? HidNpadIdType_Handheld : HidNpadIdType(slot); }

    void refresh(bool force) {
        for (int i = 0; i < 9; i++) {
            u32 set = hidGetNpadStyleSet(idOf(i)); u32 style = 0;
            const u32 prio[] = {
                HidNpadStyleTag_NpadFullKey, HidNpadStyleTag_NpadJoyDual,
                HidNpadStyleTag_NpadJoyLeft, HidNpadStyleTag_NpadJoyRight,
                HidNpadStyleTag_NpadHandheld
            };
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
            if (sl.segCount < 10) sl.segs[sl.segCount++] = {t + off, t + off + dur, value(amp)};
        };
        switch (p) {
            case VibPattern::Click:
                add(0, 32, 0.22f);
                break;
            case VibPattern::Neutral:
            case VibPattern::Short:
                add(0, 115, 0.42f);
                break;
            case VibPattern::Double:
                add(0, 95, 0.62f);
                add(195, 95, 0.62f);
                break;
            case VibPattern::TripleSpy:
                add(0, 125, 0.90f);
                add(220, 125, 0.90f);
                add(440, 155, 0.95f);
                break;
            case VibPattern::LongStrong:
                add(0, 440, 0.92f);
                break;
            case VibPattern::DemoAll:
                // Demonstração pública dos padrões (1 -> 2 -> 3 pulsos); não usar com segredo.
                add(0, 115, 0.42f);
                add(560, 95, 0.62f);
                add(760, 95, 0.62f);
                add(1320, 125, 0.90f);
                add(1540, 125, 0.90f);
                add(1760, 155, 0.95f);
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
