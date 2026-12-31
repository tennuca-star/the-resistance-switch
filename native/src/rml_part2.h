// rml_part2.h — Controlador RmlUi de todas as telas da Parte 2
// (Quem vai jogar, Pre-jogo, Cortina, Papel, Debate/Start, Rodada Intro,
//  Intersticial, Equipe + Placar de Futebol rotativo, Votacao, Resultado,
//  Missao Secreta, Revelacao com embaralhamento 4.2s, Dossie, Tiro Final, Fim, Pausa).
#pragma once

#include "rml_backend.h"
#include "game_core.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace rml_part2 {

enum class Phase {
    Quem = 0,
    PreJogo,
    Cortina,
    Papel,
    Debate,
    RodadaIntro,
    Intersticial,
    Equipe,
    Votacao,
    VotacaoResultado,
    Missao,
    Revelacao,
    Dossie,
    TiroFinal,
    Fim,
    Pausa,
};

struct SeatItem {
    int agentIdx = 0;        // 0..17
    std::string name;
    bool isBot = false;
    bool isSpy = false;
    std::string roleLabel;   // "Resistência", "Infiltrado", "Comandante", ...
    int missionHist[5] = {0}; // 0:none, 1:win, 2:lose, 3:now
    std::vector<int> voteHist; // 1:yes, 0:no
};

struct DossierRound {
    bool played = false;
    bool resWon = false;
    std::vector<int> teamSeatIds;
    std::vector<int> approvers;
    std::vector<int> rejecters;
    int sabotages = 0;
};

struct ViewData {
    Phase phase = Phase::Quem;
    int playerCount = 8;
    std::vector<SeatItem> seats;
    int cursor = 0;
    int leaderIdx = 0;
    int roundIdx = 0;        // 0..4
    int resScore = 0;
    int spyScore = 0;
    int rejects = 0;
    int missionResults[5] = {0}; // 0:none, 1:win, 2:lose
    int scorePanel = 0;      // 0: mensagem, 1: R1-R5 + rejeicoes
    bool openVote = false;
    bool simultaneous = false;

    // Equipe
    std::vector<int> picked; // indices 0..n-1

    // Papel / Cortina
    int rolePersonIdx = 0;
    std::string roleHeadline; // "Resistência" / "Infiltrado" / "Comandante" ...
    std::string roleTask;
    std::string rolePartnersCap;
    std::vector<int> rolePartnerSeats;
    bool roleIsRed = false;

    // Rodada Intro / Intersticial
    std::string introEyebrow;
    std::string interWord;
    std::string interTone;   // "green" or "blue"

    // Votacao
    int voterIdx = 0;
    std::vector<int> votes;  // -1: pending, 0: reject, 1: approve
    bool voteApproved = false;
    int voteYesCount = 0;
    int voteNoCount = 0;

    // Missao
    int missionQueueIdx = 0;
    std::vector<int> missionTeam;    // seat indices in mission
    std::vector<int> missionDone;    // 0: pending, 1: done
    bool correctedResSabotage = false;

    // Revelacao
    std::vector<int> revealCards;    // 1: ok, 0: sab
    bool revealShuffling = true;
    int revealFlippedCount = 0;
    bool revealResWon = true;
    double revealElapsed = 0.0;      // para animacao de embaralhamento 4.2s

    // Dossie
    DossierRound dossier[5];

    // Fim / Pausa
    bool resWonGame = true;
    int fimFocus = 0;    // 0: Jogar de novo, 1: Voltar a Home
    int pauseFocus = 0;  // 0: Voltar ao jogo, 1: Sair para a Home

    // Barra de tempo (0..100, <0 desliga) + toast
    int autoProgressPct = -1;
    std::string toastText;
};

class BubblingClickListener final : public Rml::EventListener {
public:
    std::string pending;
    void ProcessEvent(Rml::Event& ev) override {
        Rml::Element* el = ev.GetTargetElement();
        while (el) {
            Rml::String act = el->GetAttribute<Rml::String>("data-act", "");
            if (!act.empty()) {
                pending = act;
                ev.StopPropagation();
                return;
            }
            el = el->GetParentNode();
        }
    }
};

struct Screen {
    Rml::ElementDocument* doc = nullptr;
    BubblingClickListener listener;
    bool loaded = false;
    std::string lastRenderedHtml;
    std::string lastGlowSrc;
    bool lastGlowOn = false;

    bool load(rml_bridge::Runtime& rt) {
        if (loaded && doc) return true;
        if (!rt.ok || !rt.ctx) return false;
        doc = rt.ctx->LoadDocument("ui/part2.rml");
        if (!doc) return false;
        if (auto* st = doc->GetElementById("p2-stage")) {
            st->AddEventListener(Rml::EventId::Click, &listener);
        }
        doc->Hide();
        loaded = true;
        lastRenderedHtml.clear();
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

    static std::string esc(const std::string& s) {
        std::string o;
        o.reserve(s.size());
        for (char c : s) {
            if (c == '&') o += "&amp;";
            else if (c == '<') o += "&lt;";
            else if (c == '>') o += "&gt;";
            else if (c == '"') o += "&quot;";
            else o += c;
        }
        return o;
    }

    static std::string upperPt(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (size_t i = 0; i < s.size(); i++) {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if (c >= 'a' && c <= 'z') {
                out.push_back(char(c - 32));
            } else if (c == 0xC3 && i + 1 < s.size()) {
                unsigned char n = static_cast<unsigned char>(s[i + 1]);
                if (n >= 0xA0 && n <= 0xBE) {
                    out.push_back(char(0xC3));
                    out.push_back(char(n - 0x20));
                    i++;
                } else {
                    out.push_back(char(c));
                }
            } else {
                out.push_back(char(c));
            }
        }
        return out;
    }

    static int namePx(const std::string& nm, int basePx, int cardW) {
        int len = 0;
        for (unsigned char c : nm) if ((c & 0xC0) != 0x80) len++;
        len = std::max(1, len);
        int fit = int((cardW - 28) / (len * 0.44));
        return std::max(24, std::min(basePx, fit));
    }

    static std::string agentSrc(int idx) {
        int a = ((idx % 18) + 18) % 18 + 1;
        char buf[48];
        std::snprintf(buf, sizeof(buf), "agents/agente_%02d.jpg", a);
        return buf;
    }

    static std::string agentCircleSrc(int idx) {
        int a = ((idx % 18) + 18) % 18 + 1;
        char buf[56];
        std::snprintf(buf, sizeof(buf), "agents/agente_%02d_circle.png", a);
        return buf;
    }

    static std::string coverPhotoImg(int agentIdx, int w, int h) {
        int sx = 0, sy = 0, sw = 500, sh = 500;
        if (w >= h && w > 0) {
            sw = 500;
            sh = std::max(1, std::min(500, int(std::lround(500.0 * double(h) / double(w)))));
            sx = 0;
            sy = std::max(0, std::min(500 - sh, int(std::lround(double(500 - sh) * 0.02))));
        } else if (h > 0) {
            sh = 500;
            sw = std::max(1, std::min(500, int(std::lround(500.0 * double(w) / double(h)))));
            sx = std::max(0, std::min(500 - sw, int(std::lround(double(500 - sw) * 0.42))));
            sy = 0;
        }
        char buf[240];
        std::snprintf(buf, sizeof(buf),
            "<img class=\"pcard-photo\" src=\"%s\" rect=\"%d %d %d %d\" style=\"left:0dp;top:0dp;width:100%%;height:100%%;\"/>",
            agentSrc(agentIdx).c_str(), sx, sy, sw, sh);
        return buf;
    }

    static std::string appHeaderHtml(const char* titleImg, int wDp) {
        char buf[256];
        std::snprintf(buf, sizeof(buf),
            "<div class=\"app-header\">"
            "<img class=\"p1-title-img\" style=\"width:%ddp;height:106dp;margin-top:4dp;\" src=\"icons/%s\"/>"
            "<div class=\"header-gold-bar\"></div></div>",
            wDp, titleImg);
        return buf;
    }

    static std::string footHtml(const std::vector<std::pair<std::string, std::string>>& items,
                                const std::string& voteMode = "") {
        std::string h = std::string("<div class=\"app-footer") + (voteMode.empty() ? "" : " vote-foot") + "\">";
        for (size_t i = 0; i < items.size(); i++) {
            const auto& ic = items[i].first;
            const auto& lb = items[i].second;
            std::string img = "icons/dots_r_gold.png";
            if (ic == "stick") img = "icons/footer_stick.png";
            else if (ic == "u") img = "icons/dots_u_gold.png";
            else if (ic == "d") img = "icons/dots_d_gold.png";
            else if (ic == "l") img = "icons/dots_l_gold.png";
            else if (ic == "r") img = "icons/dots_r_gold.png";
            else if (ic == "ud") img = "icons/dots_ud_gold.png";
            else if (ic == "+") img = "icons/btn_plus.png";

            if (!voteMode.empty()) {
                std::string pillCls = (i == 0) ? (voteMode == "mission" ? "blue" : "green") : "red";
                std::string act = (i == 0) ? "vote-left" : "vote-right";
                h += "<div class=\"foot-pill " + pillCls + "\" data-act=\"" + act + "\">"
                   + "<img class=\"footer-icon\" src=\"" + img + "\"/>"
                   + "<span class=\"footer-label\">" + lb + "</span></div>";
            } else {
                h += "<div class=\"footer-item\"><img class=\"footer-icon\" src=\"" + img + "\"/>"
                   + "<span class=\"footer-label\">" + lb + "</span></div>";
            }
        }
        h += "</div>";
        return h;
    }

    static std::string scoreHtml(const ViewData& v, const std::string& msgHtml,
                                 const std::string& subHtml, bool staticMsg) {
        auto pips = [](int sc) {
            std::string p = "<div class=\"score-pips\">";
            for (int i = 0; i < 3; i++) p += std::string("<span class=\"score-pip") + (i < sc ? " f" : "") + "\"></span>";
            p += "</div>";
            return p;
        };
        bool blueLead = v.resScore > v.spyScore;
        bool redLead = v.spyScore > v.resScore;

        std::string h = "<div class=\"p2-score\">";
        // Left: Resistencia
        h += std::string("<div class=\"score-side blue") + (blueLead ? " lead" : "") + "\">"
           + "<div class=\"score-id\"><img class=\"score-ico\" src=\"icons/ico_score_shield.png\"/><span class=\"score-nm\">RESISTÊNCIA</span></div>"
           + "<div class=\"score-nums\"><div class=\"score-val-row\"><span class=\"score-big\">" + std::to_string(v.resScore)
           + "</span><span class=\"score-slash\">/ 3</span></div>" + pips(v.resScore) + "</div></div>";

        // Center: Message OR R1..R5 + rejects
        bool showRounds = (!staticMsg && v.scorePanel == 1);
        h += "<div class=\"score-center\">";
        h += std::string("<div class=\"score-panel") + (showRounds ? " hidden" : "") + "\">"
           + "<div class=\"score-msg-big\">" + msgHtml + "</div>"
           + (subHtml.empty() ? "" : "<div class=\"score-msg-sub\">" + subHtml + "</div>")
           + "</div>";

        h += std::string("<div class=\"score-panel") + (showRounds ? "" : " hidden") + "\"><div class=\"score-rounds\">";
        for (int r = 0; r < 5; r++) {
            std::string bcls = (v.missionResults[r] == 1) ? " win"
                             : (v.missionResults[r] == 2) ? " lose"
                             : (r == v.roundIdx ? " now" : "");
            std::string rlbl = "R" + std::to_string(r + 1)
                             + ((r == 3 && v.playerCount >= 7) ? "<img class=\"star-ic\" src=\"icons/ic_star_gold.png\"/>" : "");
            h += "<div class=\"score-ball" + bcls + "\"><span>" + rlbl + "</span></div>";
        }
        h += "</div><div class=\"score-rejects\"><span class=\"rej-lab\">Equipes recusadas seguidas</span>";
        for (int k = 0; k < 5; k++) {
            h += std::string("<img class=\"rej-dot\" src=\"icons/") + (k < v.rejects ? "rej_filled.png" : "rej_empty.png") + "\"/>";
        }
        h += "<span class=\"rej-warn\">5 = Infiltrados vencem</span></div></div>";
        h += "<div class=\"header-gold-bar\"></div></div>";

        // Right: Infiltrados
        h += std::string("<div class=\"score-side red") + (redLead ? " lead" : "") + "\">"
           + "<div class=\"score-id\"><img class=\"score-ico\" src=\"icons/ico_score_swords.png\"/><span class=\"score-nm\">INFILTRADOS</span></div>"
           + "<div class=\"score-nums\"><div class=\"score-val-row\"><span class=\"score-big\">" + std::to_string(v.spyScore)
           + "</span><span class=\"score-slash\">/ 3</span></div>" + pips(v.spyScore) + "</div></div>";
        h += "</div>";
        return h;
    }

    static std::string histHtml(const SeatItem& s, bool compactDots) {
        std::string dc = compactDots ? "pcard-hdot sm" : "pcard-hdot";
        std::string h = "<div class=\"pcard-hist\"><div class=\"pcard-hgroup\"><span class=\"pcard-hlab\">MISSÕES</span><div class=\"pcard-hrow\">";
        for (int r = 0; r < 5; r++) {
            const char* ic = "dot_m_empty.png";
            if (s.missionHist[r] == 1) ic = "dot_m_win.png";
            else if (s.missionHist[r] == 2) ic = "dot_m_lose.png";
            else if (s.missionHist[r] == 3) ic = "dot_m_now.png";
            h += "<img class=\"" + dc + "\" src=\"icons/" + ic + "\"/>";
        }
        h += "</div></div><div class=\"pcard-hsep\"></div><div class=\"pcard-hgroup\"><span class=\"pcard-hlab\">VOTOS</span><div class=\"pcard-hrow\">";
        int totalV = int(s.voteHist.size());
        for (int k = 0; k < 5; k++) {
            int idx = totalV - 5 + k;
            const char* ic = "dot_v_empty.png";
            if (idx >= 0) ic = (s.voteHist[idx] == 1) ? "dot_v_yes.png" : "dot_v_no.png";
            h += "<img class=\"" + dc + "\" src=\"icons/" + ic + "\"/>";
        }
        h += "</div></div></div>";
        return h;
    }

    static std::string buildGridHtml(const ViewData& v, bool seatSetupMode, bool showPicked,
                                     bool showCursor, bool showRoles) {
        int n = int(v.seats.size());
        bool tall = (n <= 6);
        int cw = (n == 5) ? 330 : (n == 6) ? 282 : (n <= 8) ? 416 : 334;
        int ch = seatSetupMode ? (tall ? 600 : 352)
               : showRoles     ? (tall ? 510 : 292)
                               : (tall ? 580 : 340);
        int row1 = (n <= 6) ? n : (n <= 8 ? 4 : 5);
        int rows = (n <= 6) ? 1 : 2;
        bool compactDots = (n == 5 || n == 6);

        std::string h = "<div class=\"p2-board-stage\">";
        int idx = 0;
        for (int r = 0; r < rows; r++) {
            int cnt = (r == 0) ? row1 : (n - row1);
            h += "<div class=\"p2-card-row\">";
            for (int c = 0; c < cnt && idx < n; c++, idx++) {
                const auto& s = v.seats[idx];
                bool isCur = showCursor && (idx == v.cursor);
                bool isPick = showPicked && (std::find(v.picked.begin(), v.picked.end(), idx) != v.picked.end());
                std::string ov;
                if (tall) {
                    ov = isPick ? (isCur ? "card_ov_tall_picked_cursor.png" : "card_ov_tall_picked.png")
                                : (isCur ? "card_ov_tall_cursor.png" : "card_ov_tall_neutral.png");
                } else {
                    ov = isPick ? (isCur ? "card_ov_picked_cursor.png" : "card_ov_picked.png")
                                : (isCur ? "card_ov_cursor.png" : "card_ov_neutral.png");
                }

                std::string act = seatSetupMode ? ("seat-" + std::to_string(idx)) : ("card-" + std::to_string(idx));
                char wh[96];
                std::snprintf(wh, sizeof(wh), "width:%ddp;height:%ddp;", cw, ch);
                h += "<div class=\"pcard" + std::string(isCur ? " cursor" : "") + "\" data-act=\"" + act + "\" style=\"" + wh + "\">";
                h += coverPhotoImg(s.agentIdx, cw, ch);
                h += "<img class=\"pcard-ov\" src=\"icons/" + ov + "\"/>";

                if (seatSetupMode) {
                    h += "<img class=\"pcard-chev-up\" data-act=\"swap-up-" + std::to_string(idx) + "\" src=\"icons/ico_chev_up.png\"/>";
                    h += "<img class=\"pcard-chev-dn\" data-act=\"swap-dn-" + std::to_string(idx) + "\" src=\"icons/ico_chev_dn.png\"/>";
                    h += "<img class=\"pcard-bot-seat" + std::string(s.isBot ? " on" : "")
                       + "\" data-act=\"bot-" + std::to_string(idx) + "\" src=\"icons/"
                       + (s.isBot ? "ico_bot_gold.png" : "ico_bot.png") + "\"/>";
                    std::string up = upperPt(s.name);
                    int fpx = namePx(up, 68, cw);
                    h += "<div class=\"pcard-nm seat-nm\" style=\"font-size:" + std::to_string(fpx) + "dp;\">" + esc(up) + "</div>";
                } else {
                    if (isPick) h += "<img class=\"pcard-pick\" src=\"icons/ico_picked_check.png\"/>";
                    if (idx == v.leaderIdx) h += "<img class=\"pcard-crown\" src=\"icons/ico_crown_badge.png\"/>";
                    else if (idx == (v.leaderIdx + 1) % std::max(1, n)) h += "<img class=\"pcard-next\" src=\"icons/ico_next_badge.png\"/>";
                    if (s.isBot) h += "<img class=\"pcard-bot\" src=\"icons/ico_bot.png\"/>";
                    if (showRoles) {
                        std::string rc = s.isSpy ? "red" : "blue";
                        h += "<div class=\"pcard-state-wrap\"><div class=\"pcard-state " + rc + "\"><span>" + esc(upperPt(s.roleLabel)) + "</span></div></div>";
                    }
                    std::string up = upperPt(s.name);
                    int fpx = namePx(up, tall ? 76 : 66, cw);
                    h += "<div class=\"pcard-nm\" style=\"font-size:" + std::to_string(fpx) + "dp;\">" + esc(up) + "</div>";
                    h += histHtml(s, compactDots);
                }
                h += "</div>";
            }
            h += "</div>";
        }
        h += "</div>";
        return h;
    }

    static std::string buildMiniRowHtml(const ViewData& v, bool onlyMissionTeam, bool resultMode) {
        std::vector<int> list;
        if (onlyMissionTeam) list = v.missionTeam;
        else for (int i = 0; i < int(v.seats.size()); i++) list.push_back(i);

        int cnt = int(list.size());
        int w = (cnt <= 5) ? 250 : (cnt <= 6) ? 228 : (cnt <= 8) ? 202 : 168;
        int hPx = int(std::lround(w * 1.18));

        std::string h = "<div class=\"mini-row\">";
        for (int pos = 0; pos < cnt; pos++) {
            int seatId = list[pos];
            if (seatId < 0 || seatId >= int(v.seats.size())) continue;
            const auto& s = v.seats[seatId];

            std::string cardCls, stCls, stTxt, ov = "mini_ov_wait.png";
            if (resultMode) {
                bool app = (seatId < int(v.votes.size()) && v.votes[seatId] == 1);
                stCls = app ? "approved" : "rejected";
                stTxt = app ? "<img class=\"micro-ic-sm\" src=\"icons/ic_check_white.png\"/><span>APROVOU</span>"
                            : "<img class=\"micro-ic-sm\" src=\"icons/ic_cross_red.png\"/><span>RECUSOU</span>";
                ov = app ? "mini_ov_voted.png" : "mini_ov_rejected.png";
            } else if (onlyMissionTeam) {
                bool done = (pos < int(v.missionDone.size()) && v.missionDone[pos] == 1);
                bool turn = (!v.simultaneous && !done && pos == v.missionQueueIdx);
                if (done) { stCls = "voted"; stTxt = "<span>VOTO FEITO</span>"; ov = "mini_ov_voted.png"; }
                else if (turn) { cardCls = " turn"; stCls = "turn"; stTxt = "<span>SUA VEZ</span>"; ov = "mini_ov_turn.png"; }
                else { cardCls = " wait"; stCls = "wait"; stTxt = "<span>FALTA VOTAR</span>"; ov = "mini_ov_wait.png"; }
            } else {
                bool done = (seatId < int(v.votes.size()) && v.votes[seatId] >= 0);
                bool turn = (!v.simultaneous && !done && seatId == v.voterIdx);
                if (done) { stCls = "done"; stTxt = "<img class=\"micro-ic-sm\" src=\"icons/ic_check_dark.png\"/><span>VOTOU</span>"; ov = "mini_ov_done.png"; }
                else if (turn) { cardCls = " turn"; stCls = "turn"; stTxt = "<span>SUA VEZ</span>"; ov = "mini_ov_turn.png"; }
                else { cardCls = " wait"; stCls = "wait"; stTxt = "<span>FALTA VOTAR</span>"; ov = "mini_ov_wait.png"; }
            }

            char wh[96];
            std::snprintf(wh, sizeof(wh), "width:%ddp;height:%ddp;", w, hPx);
            std::string up = upperPt(s.name);
            int fpx = namePx(up, cnt <= 6 ? 42 : 36, w);
            h += "<div class=\"mcard" + cardCls + "\" style=\"" + wh + "\">"
               + coverPhotoImg(s.agentIdx, w, hPx)
               + "<img class=\"pcard-ov\" src=\"icons/" + ov + "\"/>"
               + "<div class=\"mcard-st-wrap\"><div class=\"mcard-st " + stCls + "\">" + stTxt + "</div></div>"
               + "<div class=\"mcard-nm\" style=\"font-size:" + std::to_string(fpx) + "dp;\">" + esc(up) + "</div>"
               + "</div>";
        }
        h += "</div>";
        return h;
    }

    static std::string buildDossierHtml(const ViewData& v) {
        game::MissionTableRow row{};
        game::missionTable(std::max(5, std::min(10, v.playerCount)), row);
        std::string h = appHeaderHtml("title_historico_da_partida.png", 711) + "<div class=\"dcols\">";
        for (int r = 0; r < 5; r++) {
            const auto& d = v.dossier[r];
            bool isNow = (!d.played && r == v.roundIdx);
            std::string ccls = d.played ? (d.resWon ? " win" : " lose") : (isNow ? " now" : "");
            std::string rcls = d.played ? (d.resWon ? " win" : " lose") : (isNow ? " now" : "");
            std::string rtxt = d.played
                ? (d.resWon ? "<img class=\"micro-ic-sm\" src=\"icons/ic_check_white.png\"/><span>RESISTÊNCIA</span>"
                            : "<img class=\"micro-ic-sm\" src=\"icons/ic_cross_red.png\"/><span>SABOTADA</span>")
                : (isNow ? "<span>AGORA</span>" : "<span>AGUARDANDO</span>");

            h += "<div class=\"dcol" + ccls + "\"><div class=\"dhead\"><span class=\"dhead-r\">RODADA "
               + std::to_string(r + 1) + "</span><div class=\"dhead-res" + rcls + "\">" + rtxt + "</div></div>";

            if (d.played) {
                h += "<div class=\"dbody\"><div class=\"dlabel\">EQUIPE</div>";
                for (int sid : d.teamSeatIds) {
                    if (sid >= 0 && sid < int(v.seats.size())) {
                        h += "<div class=\"dperson\"><img class=\"dperson-img\" src=\""
                           + agentCircleSrc(v.seats[sid].agentIdx) + "\"/><span>" + esc(v.seats[sid].name) + "</span></div>";
                    }
                }
                h += "<div class=\"dlabel\" style=\"margin-top:10dp;\">"
                   + std::string(v.openVote ? "VOTAÇÃO ABERTA" : "VOTAÇÃO SECRETA") + "</div>"
                   + "<div class=\"dcount-row\"><div class=\"dpill-ok\"><img class=\"micro-ic-sm\" src=\"icons/ic_check_green.png\"/><span>" + std::to_string(d.approvers.size()) + " aprovaram</span></div>"
                   + "<div class=\"dpill-no\"><img class=\"micro-ic-sm\" src=\"icons/ic_cross_red.png\"/><span>" + std::to_string(d.rejecters.size()) + " recusaram</span></div></div>";
                if (d.sabotages > 0) {
                    h += "<div class=\"dmission bad\"><img class=\"micro-ic-sm\" src=\"icons/ic_cross_red.png\"/><span>" + std::to_string(d.sabotages)
                       + (d.sabotages > 1 ? " sabotagens" : " sabotagem") + "</span></div>";
                } else {
                    h += "<div class=\"dmission ok\"><img class=\"micro-ic-sm\" src=\"icons/ic_check_blue.png\"/><span>Nenhuma sabotagem</span></div>";
                }
                h += "</div>";
            } else {
                h += "<div class=\"dempty\"><span class=\"dempty-n\">" + std::to_string(row.missions[r])
                   + "</span><span>pessoas na missão</span></div>";
            }
            h += "</div>";
        }
        h += "</div>" + footHtml({{"d", "Voltar"}});
        return h;
    }

    void sync(const ViewData& v) {
        if (!loaded || !doc) return;

        // 1. Mood radial glow
        std::string glowSrc;
        bool glowOn = false;
        if (v.phase == Phase::PreJogo || v.phase == Phase::Debate || v.phase == Phase::RodadaIntro || v.phase == Phase::Pausa) {
            glowOn = true; glowSrc = "icons/glow_mood_gold.png";
        } else if (v.phase == Phase::Papel) {
            glowOn = true; glowSrc = v.roleIsRed ? "icons/glow_mood_red.png" : "icons/glow_mood_blue.png";
        } else if (v.phase == Phase::Intersticial) {
            glowOn = true; glowSrc = (v.interTone == "green") ? "icons/glow_mood_green.png" : "icons/glow_mood_blue.png";
        } else if (v.phase == Phase::VotacaoResultado) {
            glowOn = true; glowSrc = v.voteApproved ? "icons/glow_mood_green.png" : "icons/glow_mood_red.png";
        }
        if (auto* gl = doc->GetElementById("p2-mood-glow")) {
            if (glowOn != lastGlowOn) { gl->SetClass("on", glowOn); lastGlowOn = glowOn; }
            if (glowOn && glowSrc != lastGlowSrc) { gl->SetAttribute("src", glowSrc); lastGlowSrc = glowSrc; }
        }

        // 2. Build screen HTML (only calls SetInnerRML if changed -> 60 FPS zero-cost idle!)
        std::string html;
        game::MissionTableRow mrow{};
        game::missionTable(std::max(5, std::min(10, v.playerCount)), mrow);
        int needTeam = mrow.missions[std::max(0, std::min(4, v.roundIdx))];

        switch (v.phase) {
            case Phase::Quem:
                html = appHeaderHtml("title_quem_vai_jogar.png", 556)
                     + buildGridHtml(v, true, false, true, false)
                     + footHtml({{"stick", "Mover seleção"}, {"ud", "Trocar pessoa"}, {"l", "Robô"}, {"d", "Voltar"}, {"r", "Começar"}});
                break;

            case Phase::PreJogo:
                html = appHeaderHtml("title_a_resistencia.png", 491)
                     + "<div class=\"p2-center\" data-act=\"advance\">"
                     + "<div class=\"kicker\">" + std::to_string(v.playerCount) + " JOGADORES NA MESA</div>"
                     + "<img style=\"width:1275dp;height:210dp;\" src=\"icons/title_vai_comecar.png\"/>"
                     + "<div class=\"moment-sub\"><span class=\"who\">Estão preparados?</span><br/>"
                     + "Agora cada um vai ver seu papel em segredo, um de cada vez. Ninguém espia a tela do outro!</div></div>"
                     + footHtml({{"r", "Continuar"}});
                break;

            case Phase::Cortina: {
                std::string pName = (v.rolePersonIdx >= 0 && v.rolePersonIdx < int(v.seats.size()))
                    ? upperPt(v.seats[v.rolePersonIdx].name) : "JOGADOR";
                html = appHeaderHtml("title_a_resistencia.png", 491)
                     + "<div class=\"p2-center\">"
                     + "<div class=\"kicker\">PESSOA " + std::to_string(v.rolePersonIdx + 1) + " DE " + std::to_string(v.playerCount) + "</div>"
                     + "<img class=\"curtain-eye\" src=\"icons/ico_eye_closed.png\"/>"
                     + "<div class=\"curtain-name\">" + esc(pName) + "</div>"
                     + "<div class=\"p2-btn gold sel\" data-act=\"advance\"><span>SOU EU</span></div></div>"
                     + footHtml({{"r", "Confirmar"}});
                break;
            }

            case Phase::Papel: {
                const SeatItem fallback{};
                const SeatItem& ps = (v.rolePersonIdx >= 0 && v.rolePersonIdx < int(v.seats.size()))
                    ? v.seats[v.rolePersonIdx] : fallback;
                std::string up = upperPt(ps.name);
                std::string colCls = v.roleIsRed ? "red-txt" : "blue-txt";
                std::string ov = v.roleIsRed ? "role_ov_red.png" : "role_ov_blue.png";
                html = appHeaderHtml("title_a_resistencia.png", 491)
                     + "<div class=\"role-wrap\">"
                     + "<div class=\"role-card\">" + coverPhotoImg(ps.agentIdx, 540, 580)
                     + "<img class=\"pcard-ov\" src=\"icons/" + ov + "\"/>"
                     + "<div class=\"role-card-nm\" style=\"font-size:" + std::to_string(namePx(up, 84, 540)) + "dp;\">" + esc(up) + "</div></div>"
                     + "<div class=\"role-info\">"
                     + "<div class=\"kicker\" style=\"margin-bottom:4dp;\">PESSOA " + std::to_string(v.rolePersonIdx + 1) + " DE " + std::to_string(v.playerCount) + "</div>"
                     + "<div class=\"role-you-are\">Você é <span class=\"" + colCls + "\">" + esc(v.roleHeadline) + "</span></div>"
                     + "<div class=\"role-task\">" + esc(v.roleTask) + "</div>";
                if (!v.rolePartnerSeats.empty()) {
                    html += "<div class=\"role-cap " + colCls + "\">" + esc(upperPt(v.rolePartnersCap)) + "</div><div class=\"role-partners\">";
                    for (int pid : v.rolePartnerSeats) {
                        if (pid >= 0 && pid < int(v.seats.size())) {
                            std::string pn = upperPt(v.seats[pid].name);
                            html += "<div class=\"partner-card\">" + coverPhotoImg(v.seats[pid].agentIdx, 190, 224)
                                  + "<img class=\"pcard-ov\" src=\"icons/partner_ov_red.png\"/>"
                                  + "<div class=\"partner-nm\" style=\"font-size:" + std::to_string(namePx(pn, 38, 190)) + "dp;\">" + esc(pn) + "</div></div>";
                        }
                    }
                    html += "</div>";
                } else {
                    html += std::string("<img class=\"role-big-ico\" src=\"icons/") + (v.roleIsRed ? "ico_score_swords.png" : "ico_score_shield.png") + "\"/>";
                }
                html += "</div></div><div class=\"p2-btn-row\"><div class=\"p2-btn gold sel\" data-act=\"advance\"><span>ENTENDI</span></div></div>"
                      + footHtml({{"r", "Confirmar"}});
                break;
            }

            case Phase::Debate:
                html = appHeaderHtml("title_a_resistencia.png", 491)
                     + "<div class=\"p2-center\">"
                     + "<div class=\"kicker\">TODO MUNDO JÁ SABE SEU PAPEL</div>"
                     + "<img style=\"width:1113dp;height:210dp;\" src=\"icons/title_hora_de_debater.png\"/>"
                     + "<div class=\"moment-sub\">Conversem, desconfiem, façam as promessas de vocês.<br/>Quando estiverem prontos, apertem o Start.</div>"
                     + "<div class=\"p2-btn gold wide sel\" style=\"margin-top:34dp;\" data-act=\"start-match\"><span>PRESSIONE START PARA INICIAR</span></div></div>"
                     + footHtml({{"+", "Start"}});
                break;

            case Phase::RodadaIntro: {
                const SeatItem fallback{};
                const SeatItem& ld = (v.leaderIdx >= 0 && v.leaderIdx < int(v.seats.size()))
                    ? v.seats[v.leaderIdx] : fallback;
                std::string up = upperPt(ld.name);
                html = std::string("<div class=\"p2-center\" data-act=\"advance\">")
                     + "<div class=\"kicker\">" + esc(upperPt(v.introEyebrow)) + "</div>"
                     + "<div class=\"leader-row\"><div class=\"leader-photo\">"
                     + coverPhotoImg(ld.agentIdx, 300, 360)
                     + "<img class=\"pcard-ov\" src=\"icons/leader_ov_gold.png\"/>"
                     + "<img class=\"pcard-crown\" src=\"icons/ico_crown_badge.png\"/></div>"
                     + "<div class=\"leader-name\" style=\"font-size:" + std::to_string(namePx(up, 190, 1020)) + "dp;\">" + esc(up) + "</div></div>"
                     + "<div class=\"leader-call\">LÍDER, CONVOQUE <span class=\"who\">" + std::to_string(needTeam) + "</span> PESSOAS PARA A MISSÃO</div></div>";
                break;
            }

            case Phase::Intersticial: {
                bool isGreen = (v.interTone == "green");
                html = "<div class=\"p2-center\" data-act=\"advance\">"
                     + std::string("<img class=\"inter-ico\" src=\"icons/") + (isGreen ? "ico_half_yes.png" : "ico_score_shield.png") + "\"/>"
                     + "<div class=\"inter-h1 " + (isGreen ? "green-txt" : "blue-txt") + "\">" + esc(upperPt(v.interWord)) + "</div></div>";
                break;
            }

            case Phase::Equipe: {
                std::string lName = (v.leaderIdx >= 0 && v.leaderIdx < int(v.seats.size()))
                    ? upperPt(v.seats[v.leaderIdx].name) : "LÍDER";
                std::string msg = "<span class=\"who\">LÍDER " + esc(lName) + "</span>,<br/>CONVOQUE "
                                + std::to_string(needTeam) + " PESSOAS PARA A MISSÃO";
                std::string sub = std::to_string(v.picked.size()) + " de " + std::to_string(needTeam) + " escalados";
                html = scoreHtml(v, msg, sub, false)
                     + buildGridHtml(v, false, true, true, false)
                     + "<img class=\"dossier-tab\" data-act=\"dossier\" src=\"icons/dossier_tab.png\"/>"
                     + footHtml({{"stick", "Escolher"}, {"r", "Escalar"}, {"u", "Confirmar equipe"}, {"l", "Histórico"}, {"+", "Pausa"}});
                break;
            }

            case Phase::Votacao: {
                std::string sub = v.simultaneous ? "Todos votam ao mesmo tempo"
                    : ("<span class=\"who\">" + esc((v.voterIdx >= 0 && v.voterIdx < int(v.seats.size())) ? v.seats[v.voterIdx].name : "") + "</span>, aprove ou recuse a equipe");
                html = scoreHtml(v, "HORA DA VOTAÇÃO", sub, true)
                     + buildMiniRowHtml(v, false, false)
                     + "<div class=\"halves-row\">"
                     + "<div class=\"half-btn green\" data-act=\"vote-left\"><img class=\"half-ico\" src=\"icons/ico_half_yes.png\"/>"
                     + "<div class=\"half-copy\"><span class=\"half-word\">APROVAR</span>"
                     + "<div class=\"half-hint\"><img class=\"half-hint-ico\" src=\"icons/dots_l_wh.png\"/><span class=\"half-hint-txt\">Botão da esquerda</span></div></div></div>"
                     + "<div class=\"half-btn red\" data-act=\"vote-right\"><img class=\"half-ico\" src=\"icons/ico_half_no.png\"/>"
                     + "<div class=\"half-copy\"><span class=\"half-word\">RECUSAR</span>"
                     + "<div class=\"half-hint\"><img class=\"half-hint-ico\" src=\"icons/dots_r_wh.png\"/><span class=\"half-hint-txt\">Botão da direita</span></div></div></div>"
                     + "</div>"
                     + footHtml({{"l", "Aprovar"}, {"r", "Recusar"}}, "vote");
                break;
            }

            case Phase::VotacaoResultado: {
                std::string sub = v.openVote ? "Quem aprovou e quem recusou" : "Votação secreta — apenas o total";
                std::string ic = v.voteApproved ? "icons/ic_check_green.png" : "icons/ic_cross_red.png";
                std::string h1 = v.voteApproved ? "EQUIPE APROVADA" : "EQUIPE RECUSADA";
                std::string cnt = std::to_string(v.voteYesCount) + " APROVARAM · " + std::to_string(v.voteNoCount) + " RECUSARAM";
                html = scoreHtml(v, "RESULTADO DA VOTAÇÃO", sub, true)
                     + "<div class=\"res-big\"><div class=\"res-h1-row\"><img class=\"res-h1-ico\" src=\"" + ic + "\"/><span class=\"res-h1 " + (v.voteApproved ? "green-txt" : "red-txt") + "\">" + h1 + "</span></div>"
                     + "<div class=\"res-count\">" + cnt + "</div></div>"
                     + (v.openVote ? buildMiniRowHtml(v, false, true) : std::string("<div style=\"flex:1;\"></div>"))
                     + "<div class=\"p2-btn-row\" style=\"flex:1;align-items:center;\"><div class=\"p2-btn gold sel\" data-act=\"advance\"><span>CONTINUAR</span></div></div>"
                     + footHtml({{"r", "Continuar"}});
                break;
            }

            case Phase::Missao: {
                std::string curName;
                if (!v.simultaneous && v.missionQueueIdx >= 0 && v.missionQueueIdx < int(v.missionTeam.size())) {
                    int sid = v.missionTeam[v.missionQueueIdx];
                    if (sid >= 0 && sid < int(v.seats.size())) curName = v.seats[sid].name;
                }
                std::string sub = v.simultaneous ? "Convocados, façam seus votos em segredo"
                    : ("<span class=\"who\">" + esc(curName) + "</span>, faça seu voto em segredo");
                html = scoreHtml(v, "MISSÃO SECRETA", sub, true)
                     + buildMiniRowHtml(v, true, false)
                     + "<div class=\"halves-row\">"
                     + "<div class=\"half-btn blue\" data-act=\"vote-left\"><img class=\"half-ico\" src=\"icons/ico_half_ok.png\"/>"
                     + "<div class=\"half-copy\"><span class=\"half-word\">SUCESSO</span>"
                     + "<div class=\"half-hint\"><img class=\"half-hint-ico\" src=\"icons/dots_l_wh.png\"/><span class=\"half-hint-txt\">Botão da esquerda</span></div></div></div>"
                     + "<div class=\"half-btn red\" data-act=\"vote-right\"><img class=\"half-ico\" src=\"icons/ico_half_bomb.png\"/>"
                     + "<div class=\"half-copy\"><span class=\"half-word\">SABOTAR</span>"
                     + "<div class=\"half-hint\"><img class=\"half-hint-ico\" src=\"icons/dots_r_wh.png\"/><span class=\"half-hint-txt\">Botão da direita</span></div></div></div>"
                     + "</div>"
                     + footHtml({{"l", "Sucesso"}, {"r", "Sabotar"}}, "mission");
                break;
            }

            case Phase::Revelacao: {
                int nc = int(v.revealCards.size());
                std::string sub = v.correctedResSabotage
                    ? "Tentativa de sabotagem da Resistência corrigida para Sucesso"
                    : (std::to_string(nc) + " cartas · ninguém sabe quem jogou cada uma");
                std::string btnTxt = v.revealShuffling ? "EMBARALHANDO…"
                    : (v.revealFlippedCount < nc ? "VIRANDO AS CARTAS…"
                       : (v.revealResWon ? "RESISTÊNCIA PONTUA" : "SABOTADA"));
                html = scoreHtml(v, "REVELAÇÃO", sub, true) + "<div class=\"reveal-row\">";
                for (int i = 0; i < nc; i++) {
                    bool flipped = (!v.revealShuffling && i < v.revealFlippedCount);
                    if (!flipped) {
                        html += "<div id=\"rcard-" + std::to_string(i) + "\" class=\"rcard back\"></div>";
                    } else {
                        bool ok = (v.revealCards[i] == 1);
                        html += "<div id=\"rcard-" + std::to_string(i) + "\" class=\"rcard " + (ok ? "win" : "lose") + "\">"
                              + "<img class=\"rcard-ico\" src=\"icons/" + (ok ? "ico_half_ok.png" : "ico_half_bomb.png") + "\"/>"
                              + "<span class=\"rcard-word\">" + (ok ? "SUCESSO" : "SABOTAGEM") + "</span></div>";
                    }
                }
                html += "</div><div class=\"p2-btn-row\"><div class=\"p2-btn gold sel\" data-act=\"advance\"><span>" + btnTxt + "</span></div></div>"
                      + footHtml({{"r", "Continuar"}});
                break;
            }

            case Phase::Dossie:
                html = buildDossierHtml(v);
                break;

            case Phase::TiroFinal:
                html = scoreHtml(v, "<span class=\"who\">ASSASSINO</span>, QUEM É O COMANDANTE?", "", true)
                     + buildGridHtml(v, false, false, true, false)
                     + footHtml({{"stick", "Escolher"}, {"r", "Atirar"}});
                break;

            case Phase::Fim: {
                std::string msg = v.resWonGame
                    ? "<span class=\"blue-txt\">RESISTÊNCIA VENCEU</span>"
                    : "<span class=\"red-txt\">INFILTRADOS VENCERAM</span>";
                html = scoreHtml(v, msg, "Os infiltrados estão marcados em vermelho", true)
                     + buildGridHtml(v, false, false, false, true)
                     + "<div class=\"p2-btn-row\">"
                     + "<div class=\"p2-btn gold" + std::string(v.fimFocus == 0 ? " sel" : "") + "\" data-act=\"fim-again\"><span>JOGAR DE NOVO</span></div>"
                     + "<div class=\"p2-btn" + std::string(v.fimFocus == 1 ? " gold sel" : "") + "\" data-act=\"fim-home\"><span>VOLTAR À HOME</span></div>"
                     + "</div>" + footHtml({{"r", "Confirmar"}});
                break;
            }

            case Phase::Pausa:
                html = appHeaderHtml("title_a_resistencia.png", 491)
                     + "<div class=\"p2-center\">"
                     + "<img class=\"pause-ico\" src=\"icons/ico_pause_badge.png\"/>"
                     + "<img style=\"width:381dp;height:170dp;\" src=\"icons/title_pausa.png\"/>"
                     + "<div class=\"pause-sub\">A partida fica esperando, do jeitinho que está.</div>"
                     + "<div class=\"p2-btn gold wide" + std::string(v.pauseFocus == 0 ? " sel" : "") + "\" data-act=\"pause-resume\"><span>VOLTAR AO JOGO</span></div>"
                     + "<div class=\"p2-btn dark wide" + std::string(v.pauseFocus == 1 ? " sel" : "") + "\" data-act=\"pause-home\"><span>SAIR PARA A HOME</span></div>"
                     + "</div>" + footHtml({{"ud", "Escolher"}, {"r", "Confirmar"}, {"+", "Voltar ao jogo"}});
                break;
        }

        if (html != lastRenderedHtml) {
            lastRenderedHtml = html;
            if (auto* st = doc->GetElementById("p2-stage")) st->SetInnerRML(html);
        }

        // 3. Animacao 60 FPS de embaralhamento real (sem reconstruir DOM!)
        if (v.phase == Phase::Revelacao && v.revealShuffling) {
            int nc = int(v.revealCards.size());
            double t = v.revealElapsed;
            double env = std::sin(std::min(1.0, t / 4.2) * 3.14159265);
            for (int i = 0; i < nc; i++) {
                if (auto* rc = doc->GetElementById("rcard-" + std::to_string(i))) {
                    double base = (i - (nc - 1) * 0.5) * 165.0;
                    double ox = std::sin(t * 4.4 + i * 2.1) * base * env;
                    double oy = std::cos(t * 5.2 + i * 1.9) * 68.0 * env;
                    char lx[32], ty[32];
                    std::snprintf(lx, sizeof(lx), "%.1fdp", ox);
                    std::snprintf(ty, sizeof(ty), "%.1fdp", oy);
                    rc->SetProperty("left", lx);
                    rc->SetProperty("top", ty);
                }
            }
        }

        // 4. Barra de progresso automatica + Toast (60 FPS sem rebuild DOM)
        if (auto* ab = doc->GetElementById("p2-auto-bar")) {
            bool on = (v.autoProgressPct >= 0);
            ab->SetClass("on", on);
            if (on) {
                if (auto* af = doc->GetElementById("p2-auto-fill")) {
                    int pct = std::max(0, std::min(100, v.autoProgressPct));
                    af->SetProperty("width", std::to_string(pct) + "%");
                }
            }
        }
        if (auto* ts = doc->GetElementById("p2-toast")) {
            bool hasT = !v.toastText.empty();
            ts->SetClass("on", hasT);
            if (hasT) ts->SetInnerRML(esc(v.toastText));
        }
    }

    void unload() {
        if (doc) { doc->Close(); doc = nullptr; }
        loaded = false;
        lastRenderedHtml.clear();
    }
};

} // namespace rml_part2
