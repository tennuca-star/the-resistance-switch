// rml_home.h — Controlador RmlUi da HOME APROVADA (HOME_APROVADA.md).
// Espelha 1:1 o HTML aprovado:
//   - Faixa principal: Nova Partida (0) + Continuar (1, so com save; sem save some e Nova Partida ocupa 1680x520)
//   - Faixa secundaria: Regras | Ajustes | Atualizar
//   - Popup "Atualizar o jogo?" integrado no proprio DOM da RmlUi
//   - Toque/clique direto no DOM + sincronizacao por mudanca (60 FPS sem custo ocioso)
#pragma once

#include "rml_backend.h"
#include "ui_home.h"
#include <algorithm>
#include <string>

namespace rml_home {

enum class ClickEvent {
    None,
    CardNew,
    CardContinue,
    CardRules,
    CardSettings,
    CardUpdate,
    OpenFocused,
    Quit,
    PopupCancel,
    PopupConfirm,
};

class HomeClickListener final : public Rml::EventListener {
public:
    ClickEvent pending = ClickEvent::None;

    void ProcessEvent(Rml::Event& event) override {
        Rml::Element* el = event.GetCurrentElement();
        if (!el) return;
        Rml::String act = el->GetAttribute<Rml::String>("data-action", "");
        if (act == "new")               pending = ClickEvent::CardNew;
        else if (act == "continue")     pending = ClickEvent::CardContinue;
        else if (act == "rules")        pending = ClickEvent::CardRules;
        else if (act == "settings")     pending = ClickEvent::CardSettings;
        else if (act == "update")       pending = ClickEvent::CardUpdate;
        else if (act == "open")         pending = ClickEvent::OpenFocused;
        else if (act == "quit")         pending = ClickEvent::Quit;
        else if (act == "popup-cancel") { pending = ClickEvent::PopupCancel; event.StopPropagation(); }
        else if (act == "popup-confirm"){ pending = ClickEvent::PopupConfirm; event.StopPropagation(); }
        else if (act == "popup-bg") {
            if (event.GetTargetElement() == el) pending = ClickEvent::PopupCancel;
        }
    }
};

struct Screen {
    Rml::ElementDocument* doc = nullptr;
    HomeClickListener listener;
    bool loaded = false;

    bool lastHasSave = false;
    int lastFocus = -1;
    bool lastPopupOpen = false;
    int lastPopupFocus = -1;
    std::string lastVersion;
    std::string lastSavePlayers;
    std::string lastSaveRound;
    bool firstSync = true;

    bool load(rml_bridge::Runtime& rt) {
        if (loaded && doc) return true;
        if (!rt.ok || !rt.ctx) return false;
        doc = rt.ctx->LoadDocument("ui/home.rml");
        if (!doc) return false;

        const char* clickIds[] = {
            "slot-new", "slot-continue", "slot-rules", "slot-settings", "slot-update",
            "btn-open", "btn-quit", "popup-backdrop", "popup-cancel", "popup-confirm"
        };
        for (const char* id : clickIds) {
            if (auto* el = doc->GetElementById(id)) {
                el->AddEventListener(Rml::EventId::Click, &listener);
            }
        }

        doc->Show();
        loaded = true;
        firstSync = true;
        return true;
    }

    void setVisible(bool visible) {
        if (!doc) return;
        if (visible && !doc->IsVisible()) doc->Show();
        else if (!visible && doc->IsVisible()) doc->Hide();
    }

    ClickEvent takeClick() {
        ClickEvent ev = listener.pending;
        listener.pending = ClickEvent::None;
        return ev;
    }

    void sync(bool hasSave, int focusIdx,
              const std::string& savePlayersStr, const std::string& saveRoundStr,
              const std::string& versionText,
              bool popupOpen = false, int popupFocus = 1) {
        if (!loaded || !doc) return;

        const bool saveChanged = firstSync || (lastHasSave != hasSave);
        if (saveChanged) {
            lastHasSave = hasSave;
            if (auto* c = doc->GetElementById("slot-continue"))
                c->SetClass("hidden", !hasSave);
            if (auto* row = doc->GetElementById("primary-row"))
                row->SetClass("single", !hasSave);
            if (auto* gl = doc->GetElementById("glow-new"))
                gl->SetAttribute("src", hasSave ? "icons/glow_primary.png" : "icons/glow_primary_single.png");
            if (auto* fl = doc->GetElementById("fill-new"))
                fl->SetAttribute("src", hasSave ? "icons/card_fill_primary.png" : "icons/card_fill_primary_single.png");
            if (auto* sh = doc->GetElementById("sheen-new"))
                sh->SetAttribute("src", hasSave ? "icons/sheen_primary.png" : "icons/sheen_primary_single.png");
            if (auto* dm = doc->GetElementById("dim-new"))
                dm->SetAttribute("src", hasSave ? "icons/dim_primary.png" : "icons/dim_primary_single.png");
        }

        const int count = hasSave ? 5 : 4;
        const int clampedFocus = std::max(0, std::min(count - 1, focusIdx));
        if (firstSync || lastFocus != clampedFocus || saveChanged) {
            lastFocus = clampedFocus;
            const char* allIds[5] = {"slot-new", "slot-continue", "slot-rules", "slot-settings", "slot-update"};
            const char* ids4[4]   = {"slot-new", "slot-rules", "slot-settings", "slot-update"};
            const char* activeId = hasSave ? allIds[clampedFocus] : ids4[clampedFocus];
            for (const char* id : allIds) {
                if (auto* el = doc->GetElementById(id)) {
                    el->SetClass("selected", std::string(id) == activeId);
                }
            }
            if (auto* bd = doc->GetElementById("border-new")) {
                const bool newSel = (clampedFocus == 0);
                const char* src = hasSave
                    ? (newSel ? "icons/border_primary_sel.png" : "icons/border_primary.png")
                    : (newSel ? "icons/border_primary_single_sel.png" : "icons/border_primary_single.png");
                bd->SetAttribute("src", src);
            }
        }

        if (firstSync || lastVersion != versionText) {
            lastVersion = versionText;
            if (auto* el = doc->GetElementById("hdr-version")) el->SetInnerRML(versionText);
        }

        if (firstSync || lastSavePlayers != savePlayersStr) {
            lastSavePlayers = savePlayersStr;
            if (auto* el = doc->GetElementById("save-players")) el->SetInnerRML(savePlayersStr);
        }

        if (firstSync || lastSaveRound != saveRoundStr) {
            lastSaveRound = saveRoundStr;
            if (auto* el = doc->GetElementById("save-round")) el->SetInnerRML(saveRoundStr);
        }

        if (firstSync || lastPopupOpen != popupOpen || lastPopupFocus != popupFocus) {
            lastPopupOpen = popupOpen;
            lastPopupFocus = popupFocus;
            if (auto* bg = doc->GetElementById("popup-backdrop"))
                bg->SetClass("show", popupOpen);
            if (auto* bCancel = doc->GetElementById("popup-cancel"))
                bCancel->SetClass("focused", popupFocus == 0);
            if (auto* bConfirm = doc->GetElementById("popup-confirm"))
                bConfirm->SetClass("focused", popupFocus != 0);
        }

        firstSync = false;
    }

    void unload() {
        if (doc) {
            doc->Close();
            doc = nullptr;
        }
        loaded = false;
        firstSync = true;
    }
};

} // namespace rml_home
