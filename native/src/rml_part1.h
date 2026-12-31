// rml_part1.h — Controlador RmlUi de todas as 9 telas da Parte 1
// (Onde jogar, Quantidade, Controles, Testar, Regras da partida,
//  Continuar, Regras 5 passos, Ajustes 4 abas + Agentes, Atualizar).
#pragma once

#include "rml_backend.h"
#include "game_core.h"
#include <algorithm>
#include <cstdio>
#include <string>

namespace rml_part1 {

enum class Page {
    Modo = 0,
    Quantidade,
    Controles,
    Testar,
    RegrasPartida,
    Continuar,
    Regras,
    Ajustes,
    Atualizar,
};

struct PopupState {
    bool open = false;
    std::string title;
    std::string text;
    std::string cancelLabel;
    std::string okLabel;
    bool showCancel = true;
    int focus = 1; // 0 = cancel, 1 = ok
};

struct ViewData {
    Page page = Page::Modo;
    // Modo
    int modoFocus = 0; // 0 = TV, 1 = Tabuleiro (em breve)
    // Quantidade
    int playerCount = 8; // 5..10
    // Controles
    int controlMode = 0; // 0 = 1 controle, 1 = Joy-Con par, 2 = 3+ controles
    int ctrlFocus = 0;   // 0..2 cenarios, 3..6 acoes (Registrar, Testar, Desligar, Ir)
    std::string ctrlMsg = "Escolha um cenário e aperte Registrar controles.";
    // Testar controles
    bool testChecked[8] = {false}; // 0:right,1:down,2:up,3:left,4:stick,5:plus,6:minus,7:slsr
    bool testLit[9] = {false};     // 0:sl,1:sr,2:minus,3:plus,4:stick,5:up,6:down,7:left,8:right
    int testFocus = 1;             // 0: reset, 1: back
    // Regras da partida
    bool completeMode = false;     // false=Classico, true=Completo
    bool openVote = false;         // false=Secreta, true=Aberta
    bool roleOn[6] = {true, true, true, true, false, false}; // Cmd, BG, Ass, FC, DC, BS
    int rpFocus = 0;               // 0:Cl,1:Cp,2:Sec,3:Ab, 4..9:roles, 10:Quem vai jogar
    // Continuar
    int savePlayers = 8;
    int saveRound = 2; // 1..5
    int saveResScore = 1;
    int saveSpyScore = 0;
    int saveMissionState[5] = {1, 0, 0, 0, 0}; // 0:none, 1:res, 2:spy
    std::string savePhaseText = "Agora é a vez de montar a equipe";
    int contFocus = 0; // 0: Retomar, 1: Apagar
    // Regras (5 passos)
    int ruleStep = 0; // 0..4
    int ruleFocus = 1; // 0: Anterior, 1: Proximo
    // Ajustes
    int settingsTab = 0; // 0:Controles, 1:Som, 2:Exibicao, 3:Agentes
    int settingsFocus = 0;
    bool rumble = true;
    int volumeLevel = 1; // 0:Silenciar, 1:Normal, 2:Alto
    int timerOption = 0; // 0..3
    int agentIdx = 0;    // 0..17
    std::string agentName = "Thiago";
    // Atualizar
    std::string versionStr = "v0.19.2";
    int updFocus = 0; // 0:Conferir, 1:Auto, 2:Offline
    bool autoCheck = true;
    int updProgress = 0; // 0..100
    std::string updProgText = "Nada baixando agora";
    std::string updBadge = "Em dia";
    std::string updStatusDesc = "Nenhuma atualização baixando agora. Toque em Conferir agora pra procurar versão nova.";
    // Popup
    PopupState popup;
};

class ClickListener final : public Rml::EventListener {
public:
    std::string pending;
    void ProcessEvent(Rml::Event& ev) override {
        Rml::Element* el = ev.GetCurrentElement();
        if (!el) return;
        Rml::String act = el->GetAttribute<Rml::String>("data-act", "");
        if (act == "popup-bg" && ev.GetTargetElement() != el) return;
        if (!act.empty()) {
            pending = act;
            ev.StopPropagation();
        }
    }
};

struct Screen {
    Rml::ElementDocument* doc = nullptr;
    ClickListener listener;
    bool loaded = false;

    bool load(rml_bridge::Runtime& rt) {
        if (loaded && doc) return true;
        if (!rt.ok || !rt.ctx) return false;
        doc = rt.ctx->LoadDocument("ui/part1.rml");
        if (!doc) return false;

        Rml::ElementList els;
        doc->QuerySelectorAll(els, "[data-act]");
        for (auto* el : els) {
            el->AddEventListener(Rml::EventId::Click, &listener);
        }
        doc->Hide();
        loaded = true;
        return true;
    }

    void setVisible(bool visible) {
        if (!doc) return;
        if (visible && !doc->IsVisible()) doc->Show();
        else if (!visible && doc->IsVisible()) doc->Hide();
    }

    std::string takeClick() {
        std::string out = listener.pending;
        listener.pending.clear();
        return out;
    }

    static void setText(Rml::ElementDocument* d, const char* id, const std::string& t) {
        if (auto* el = d->GetElementById(id)) el->SetInnerRML(t);
    }
    static void setCls(Rml::ElementDocument* d, const char* id, const char* cls, bool on) {
        if (auto* el = d->GetElementById(id)) el->SetClass(cls, on);
    }
    static void setSrc(Rml::ElementDocument* d, const char* id, const std::string& src) {
        if (auto* el = d->GetElementById(id)) el->SetAttribute("src", src);
    }

    void sync(const ViewData& v) {
        if (!loaded || !doc) return;

        static const char* kScrIds[9] = {
            "scr-modo", "scr-quantidade", "scr-controles", "scr-testar",
            "scr-regras-partida", "scr-continuar", "scr-regras", "scr-ajustes", "scr-atualizar"
        };
        int cur = int(v.page);
        for (int i = 0; i < 9; i++) setCls(doc, kScrIds[i], "active", i == cur);

        // 3.2 Modo
        if (v.page == Page::Modo) {
            setCls(doc, "modo-tv", "sel", v.modoFocus == 0);
            setCls(doc, "modo-board", "sel", v.modoFocus == 1);
        }

        // 3.3 Quantidade
        if (v.page == Page::Quantidade) {
            int n = std::max(5, std::min(10, v.playerCount));
            game::MissionTableRow row{};
            game::missionTable(n, row);
            setText(doc, "qty-num", std::to_string(n));
            setText(doc, "qty-hdr", "COM " + std::to_string(n) + " JOGADORES, FICA ASSIM:");
            setText(doc, "qty-res", std::to_string(row.resistance));
            setText(doc, "qty-spy", std::to_string(row.spies));
        }

        // 3.4 Controles
        if (v.page == Page::Controles) {
            for (int i = 0; i < 3; i++) {
                std::string id = "scen-" + std::to_string(i);
                setCls(doc, id.c_str(), "chosen", v.controlMode == i);
                setCls(doc, id.c_str(), "sel", v.ctrlFocus == i);
            }
            for (int i = 0; i < 4; i++) {
                std::string id = "ctrl-act-" + std::to_string(i);
                setCls(doc, id.c_str(), "sel", v.ctrlFocus == (3 + i));
            }
            setText(doc, "ctrl-msg", v.ctrlMsg);
        }

        // Testar controles
        if (v.page == Page::Testar) {
            static const char* tbIds[9] = {
                "tb-sl", "tb-sr", "tb-minus", "tb-plus", "tb-stick",
                "tb-up", "tb-down", "tb-left", "tb-right"
            };
            for (int i = 0; i < 9; i++) setCls(doc, tbIds[i], "lit", v.testLit[i]);
            static const char* chkIds[8] = {
                "chk-right", "chk-down", "chk-up", "chk-left",
                "chk-stick", "chk-plus", "chk-minus", "chk-slsr"
            };
            int okCnt = 0;
            for (int i = 0; i < 8; i++) {
                setCls(doc, chkIds[i], "ok", v.testChecked[i]);
                if (v.testChecked[i]) okCnt++;
            }
            if (okCnt >= 8) setText(doc, "test-verdict", "Tudo funcionando!");
            else setText(doc, "test-verdict", "Faltam " + std::to_string(8 - okCnt) + " pra conferir…");
            setCls(doc, "test-reset", "sel", v.testFocus == 0);
            setCls(doc, "test-back", "sel", v.testFocus == 1);
        }

        // 3.5 Regras da partida
        if (v.page == Page::RegrasPartida) {
            setCls(doc, "rp-classic", "chosen", !v.completeMode);
            setCls(doc, "rp-complete", "chosen", v.completeMode);
            setCls(doc, "rp-classic", "sel", v.rpFocus == 0);
            setCls(doc, "rp-complete", "sel", v.rpFocus == 1);
            setCls(doc, "rp-vote-secret", "chosen", !v.openVote);
            setCls(doc, "rp-vote-open", "chosen", v.openVote);
            setCls(doc, "rp-vote-secret", "sel", v.rpFocus == 2);
            setCls(doc, "rp-vote-open", "sel", v.rpFocus == 3);
            setCls(doc, "rp-roles-wrap", "locked", !v.completeMode);
            for (int i = 0; i < 6; i++) {
                std::string rid = "rp-role-" + std::to_string(i);
                std::string tid = "rp-tog-" + std::to_string(i);
                setCls(doc, rid.c_str(), "sel", v.rpFocus == (4 + i));
                setSrc(doc, tid.c_str(), v.roleOn[i] ? "icons/toggle_on.png" : "icons/toggle_off.png");
            }
            setCls(doc, "rp-next", "sel", v.rpFocus == 10);
        }

        // 3.13 Continuar
        if (v.page == Page::Continuar) {
            int n = std::max(5, std::min(10, v.savePlayers));
            game::MissionTableRow row{};
            game::missionTable(n, row);
            setText(doc, "cont-round", "RODADA " + std::to_string(v.saveRound) + " DE 5");
            setText(doc, "cont-res-n", std::to_string(row.resistance));
            setText(doc, "cont-spy-n", std::to_string(row.spies));
            setText(doc, "cont-line-1", std::to_string(n) + " jogadores na mesa");
            setText(doc, "cont-line-2", "Placar: Resistência " + std::to_string(v.saveResScore)
                                        + " × " + std::to_string(v.saveSpyScore) + " Infiltrados");
            setText(doc, "cont-line-3", v.savePhaseText);
            for (int r = 0; r < 5; r++) {
                std::string bid = "cont-mb-" + std::to_string(r);
                int st = v.saveMissionState[r];
                bool isNow = (r + 1 == v.saveRound && st == 0);
                setCls(doc, bid.c_str(), "win", st == 1);
                setCls(doc, bid.c_str(), "lose", st == 2);
                setCls(doc, bid.c_str(), "now", isNow);
                std::string inner = (st == 1)
                    ? "<img style=\"width:36dp;height:36dp;\" src=\"icons/ic_check_white.png\"/>"
                    : ((st == 2)
                        ? "<img style=\"width:34dp;height:34dp;\" src=\"icons/ic_cross_red.png\"/>"
                        : ("<span>" + std::to_string(row.missions[r]) + "</span>"));
                if (auto* mb = doc->GetElementById(bid)) mb->SetInnerRML(inner);
            }
            if (auto* ml = doc->GetElementById("cont-ml-3")) ml->SetInnerRML(n >= 7 ? "R4<img class=\"star-ic\" src=\"icons/ic_star_gold.png\"/>" : "R4");
            setCls(doc, "cont-resume", "sel", v.contFocus == 0);
            setCls(doc, "cont-delete", "sel", v.contFocus == 1);
        }

        // 3.13 Regras (5 passos)
        if (v.page == Page::Regras) {
            static const char* kTitles[5] = {
                "Descubra quem você é",
                "O líder monta a equipe",
                "Todo mundo vota",
                "A missão é secreta",
                "Três missões decidem"
            };
            static const char* kDescs[5] = {
                "A tela chama um por um, em segredo. Resistência não sabe quem é quem. Espiões se conhecem e fingem ser do bem.",
                "A cada rodada, um líder escolhe quem vai pra missão. Pense bem: um infiltrado na equipe pode derrubar tudo.",
                "Aprovar ou Recusar a equipe. Se recusar, o líder passa pro próximo. 5 equipes recusadas seguidas e os Infiltrados vencem na hora.",
                "Quem foi pra missão joga Sucesso ou Sabotar sem ninguém ver. Resistência só pode jogar Sucesso. Na R4 (7–10), precisa de 2 sabotagens.",
                "Resistência vence com 3 missões de sucesso. Infiltrados vencem sabotando 3 missões — ou se o Assassino acertar o Comandante."
            };
            int s = std::max(0, std::min(4, v.ruleStep));
            setSrc(doc, "rule-ico", "icons/rule_step_" + std::to_string(s + 1) + ".png");
            setText(doc, "rule-eyebrow", "PASSO " + std::to_string(s + 1) + " DE 5");
            setText(doc, "rule-title", kTitles[s]);
            setText(doc, "rule-desc", kDescs[s]);
            for (int i = 0; i < 5; i++) {
                std::string did = "rdot-" + std::to_string(i);
                setCls(doc, did.c_str(), "on", i == s);
            }
            setCls(doc, "rule-prev", "disabled", s == 0);
            setCls(doc, "rule-prev", "sel", v.ruleFocus == 0);
            setCls(doc, "rule-next", "sel", v.ruleFocus == 1);
            setText(doc, "rule-next", s == 4 ? "<span>Voltar à Home</span>" : "<span>Próximo passo</span>");
        }

        // 3.13 Ajustes
        if (v.page == Page::Ajustes) {
            int t = std::max(0, std::min(3, v.settingsTab));
            for (int i = 0; i < 4; i++) {
                setCls(doc, ("stab-" + std::to_string(i)).c_str(), "sel", i == t);
                setCls(doc, ("spanel-" + std::to_string(i)).c_str(), "active", i == t);
            }
            if (t == 0) {
                setSrc(doc, "s0-rumble-tog", v.rumble ? "icons/toggle_on.png" : "icons/toggle_off.png");
                for (int i = 0; i < 6; i++) {
                    setCls(doc, ("s0-" + std::to_string(i)).c_str(), "sel", v.settingsFocus == i);
                }
                for (int m = 0; m < 3; m++) {
                    setCls(doc, ("s0-" + std::to_string(3 + m)).c_str(), "chosen", v.controlMode == m);
                    setText(doc, ("s0-m" + std::to_string(m)).c_str(), v.controlMode == m ? "Em uso" : "Usar");
                }
            } else if (t == 1) {
                static const char* kVol[3] = {"Silenciado", "Normal (80%)", "Alto (100%)"};
                setText(doc, "s1-vol", kVol[std::max(0, std::min(2, v.volumeLevel))]);
                setSrc(doc, "s1-rumble-tog", v.rumble ? "icons/toggle_on.png" : "icons/toggle_off.png");
                for (int i = 0; i < 4; i++) setCls(doc, ("s1-" + std::to_string(i)).c_str(), "sel", v.settingsFocus == i);
            } else if (t == 2) {
                static const char* kTmr[4] = {"Desligado", "2 min", "3 min", "5 min"};
                setText(doc, "s2-timer", kTmr[std::max(0, std::min(3, v.timerOption))]);
                for (int i = 0; i < 4; i++) setCls(doc, ("s2-" + std::to_string(i)).c_str(), "sel", v.settingsFocus == i);
            } else if (t == 3) {
                int ai = ((v.agentIdx % 18) + 18) % 18;
                char imgBuf[48];
                std::snprintf(imgBuf, sizeof(imgBuf), "agents/agente_%02d.jpg", ai + 1);
                setSrc(doc, "ag-img", imgBuf);
                setText(doc, "ag-count", std::to_string(ai + 1) + " de 18");
                setText(doc, "ag-name", v.agentName);
                setCls(doc, "ag-name-box", "sel", v.settingsFocus == 0);
                setCls(doc, "ag-save", "sel", v.settingsFocus == 1);
            }
        }

        // 3.13 Atualizar
        if (v.page == Page::Atualizar) {
            setText(doc, "upd-ver", v.versionStr);
            setText(doc, "upd-prog-txt", v.updProgText);
            setText(doc, "upd-badge", v.updBadge);
            setText(doc, "upd-status-desc", v.updStatusDesc);
            if (auto* bar = doc->GetElementById("upd-bar-fill")) {
                int pct = std::max(0, std::min(100, v.updProgress));
                bar->SetProperty("width", std::to_string(pct) + "%");
            }
            setSrc(doc, "upd-auto-tog", v.autoCheck ? "icons/toggle_on.png" : "icons/toggle_off.png");
            for (int i = 0; i < 3; i++) setCls(doc, ("upd-c" + std::to_string(i)).c_str(), "sel", v.updFocus == i);
        }

        // Popup compartilhado
        setCls(doc, "p1-popup", "show", v.popup.open);
        if (v.popup.open) {
            setText(doc, "p1-pop-title", v.popup.title);
            setText(doc, "p1-pop-text", v.popup.text);
            setText(doc, "p1-pop-cancel-txt", v.popup.cancelLabel);
            setText(doc, "p1-pop-ok-txt", v.popup.okLabel);
            setCls(doc, "p1-pop-cancel", "hidden", !v.popup.showCancel);
            setCls(doc, "p1-pop-cancel", "sel", v.popup.showCancel && v.popup.focus == 0);
            setCls(doc, "p1-pop-ok", "sel", !v.popup.showCancel || v.popup.focus != 0);
        }
    }

    void unload() {
        if (doc) { doc->Close(); doc = nullptr; }
        loaded = false;
    }
};

} // namespace rml_part1
