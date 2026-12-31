// rml_home.h — Controlador RmlUi da Tela 1 (HOME NOVA).
// Carrega romfs:/ui/home.rml + common.rcss + home.rcss, sincroniza estado vivo
// do C++ (partida salva, foco do controle, relogio, versao, Joy-Con deitado)
// e escuta cliques/toques direto no DOM da RmlUi.
#pragma once

#include "rml_backend.h"
#include "ui_home.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace rml_home {

enum class ClickEvent { None, CardContinue, CardNew, CardBoard, CardRules, OpenFocused, Quit, Update };

class HomeClickListener final : public Rml::EventListener {
public:
    ClickEvent pending = ClickEvent::None;

    void ProcessEvent(Rml::Event& event) override {
        Rml::Element* el = event.GetCurrentElement();
        if (!el) return;
        Rml::String act = el->GetAttribute<Rml::String>("data-action", "");
        if (act == "continue")    pending = ClickEvent::CardContinue;
        else if (act == "new")    pending = ClickEvent::CardNew;
        else if (act == "board")  pending = ClickEvent::CardBoard;
        else if (act == "rules")  pending = ClickEvent::CardRules;
        else if (act == "open")   pending = ClickEvent::OpenFocused;
        else if (act == "quit")   pending = ClickEvent::Quit;
        else if (act == "update") pending = ClickEvent::Update;
    }
};

struct Screen {
    Rml::ElementDocument* doc = nullptr;
    HomeClickListener listener;
    bool loaded = false;

    // Cache de estado para so tocar no DOM quando algo realmente mudar (60 FPS liso)
    bool lastHasSave = false;
    int lastFocus = -1;
    bool lastSideways = false;
    std::string lastClock;
    std::string lastVersion;
    std::string lastSaveDesc;
    bool firstSync = true;

    static std::string toUpperUtf8(const std::string& s) {
        std::string out = s;
        for (size_t i = 0; i < out.size(); i++) {
            unsigned char c = static_cast<unsigned char>(out[i]);
            if (c >= 'a' && c <= 'z') {
                out[i] = char(c - 'a' + 'A');
            } else if (c == 0xC3 && i + 1 < out.size()) {
                unsigned char n = static_cast<unsigned char>(out[i + 1]);
                if (n >= 0xA0 && n <= 0xBE && n != 0xB7) {
                    out[i + 1] = char(n - 0x20);
                }
                i++;
            }
        }
        return out;
    }

    bool load(rml_bridge::Runtime& rt) {
        if (loaded && doc) return true;
        if (!rt.ok || !rt.ctx) return false;
        doc = rt.ctx->LoadDocument("ui/home.rml");
        if (!doc) return false;

        const char* clickIds[] = {
            "card-continue", "card-new", "card-board", "card-rules",
            "btn-open", "btn-quit", "btn-update"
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

    void sync(bool hasSave, int focusIdx, const std::string& saveDesc,
              const std::string& clockStr, const std::string& versionPill,
              bool sidewaysPad, const GameContent& content) {
        if (!loaded || !doc) return;

        if (firstSync || lastHasSave != hasSave) {
            lastHasSave = hasSave;
            if (auto* c = doc->GetElementById("card-continue"))
                c->SetClass("hidden", !hasSave);
            if (auto* row = doc->GetElementById("home-row")) {
                row->SetClass("cards-4", hasSave);
                row->SetClass("cards-3", !hasSave);
            }
        }

        int count = hasSave ? 4 : 3;
        int clampedFocus = std::max(0, std::min(count - 1, focusIdx));
        if (firstSync || lastFocus != clampedFocus || lastHasSave != hasSave) {
            lastFocus = clampedFocus;
            const char* ids4[4] = {"card-continue", "card-new", "card-board", "card-rules"};
            const char* ids3[3] = {"card-new", "card-board", "card-rules"};
            for (const char* id : ids4) {
                if (auto* el = doc->GetElementById(id)) el->SetClass("focused", false);
            }
            const char* activeId = hasSave ? ids4[clampedFocus] : ids3[clampedFocus];
            if (auto* el = doc->GetElementById(activeId)) el->SetClass("focused", true);
        }

        if (firstSync || lastClock != clockStr) {
            lastClock = clockStr;
            if (auto* el = doc->GetElementById("hdr-clock")) el->SetInnerRML(clockStr);
        }

        if (firstSync || lastVersion != versionPill) {
            lastVersion = versionPill;
            if (auto* el = doc->GetElementById("hdr-version")) el->SetInnerRML(versionPill);
        }

        std::string upSave = toUpperUtf8(saveDesc.empty() ? content.homeContinuarDesc : saveDesc);
        if (firstSync || lastSaveDesc != upSave) {
            lastSaveDesc = upSave;
            if (auto* el = doc->GetElementById("desc-continue")) el->SetInnerRML(upSave);
            if (auto* el = doc->GetElementById("save-badge"))
                el->SetInnerRML(toUpperUtf8(content.homeContinuarTag));
            if (auto* el = doc->GetElementById("title-continue"))
                el->SetInnerRML(toUpperUtf8(content.homeContinuarTitulo));
            if (auto* el = doc->GetElementById("title-new"))
                el->SetInnerRML(toUpperUtf8(content.homeNovaTitulo));
            if (auto* el = doc->GetElementById("lbl-choose")) el->SetInnerRML(content.rodapeEscolher);
            if (auto* el = doc->GetElementById("lbl-open")) el->SetInnerRML(content.rodapeAbrir);
            if (auto* el = doc->GetElementById("lbl-quit")) el->SetInnerRML(content.rodapeSair);
            if (auto* el = doc->GetElementById("lbl-update")) el->SetInnerRML(content.rodapeAtualizar);
        }

        if (firstSync || lastSideways != sidewaysPad) {
            lastSideways = sidewaysPad;
            if (auto* l = doc->GetElementById("ico-upd-l"))
                l->SetAttribute("src", sidewaysPad ? "icons/btn_sl.png" : "icons/btn_zl.png");
            if (auto* r = doc->GetElementById("ico-upd-r"))
                r->SetAttribute("src", sidewaysPad ? "icons/btn_sr.png" : "icons/btn_zr.png");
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
