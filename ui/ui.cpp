#include "ui/ui.h"

#include "imgui.h"

#include "game/game.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

namespace ui {
namespace {

// The layout is designed for a fixed 1280x720 canvas (the PC window and the Xbox 360 720p display).
constexpr float kWidth = 1280.0f;
constexpr float kHeight = 720.0f;
constexpr float kTopBar = 56.0f;

const ImVec4 kColBg(0.055f, 0.065f, 0.095f, 1.0f);
const ImVec4 kColPanel(0.10f, 0.12f, 0.16f, 1.0f);
const ImVec4 kColRulesBg(0.065f, 0.078f, 0.11f, 1.0f);
const ImVec4 kColText(0.90f, 0.91f, 0.93f, 1.0f);
const ImVec4 kColMuted(0.62f, 0.67f, 0.74f, 1.0f);
const ImVec4 kColAccent(0.95f, 0.72f, 0.25f, 1.0f);
const ImVec4 kColAccentDim(0.62f, 0.47f, 0.16f, 1.0f);
const ImVec4 kColInk(0.12f, 0.11f, 0.10f, 1.0f);
const ImVec4 kColGood(0.20f, 0.62f, 0.34f, 1.0f);
const ImVec4 kColGoodHover(0.26f, 0.72f, 0.41f, 1.0f);
const ImVec4 kColGoodActive(0.15f, 0.50f, 0.27f, 1.0f);
const ImVec4 kColBad(0.74f, 0.24f, 0.21f, 1.0f);
const ImVec4 kColBadHover(0.85f, 0.31f, 0.27f, 1.0f);
const ImVec4 kColBadActive(0.60f, 0.19f, 0.17f, 1.0f);
const ImVec4 kColPaper(0.91f, 0.87f, 0.78f, 1.0f);
const ImVec4 kColPaperBorder(0.55f, 0.50f, 0.40f, 1.0f);
const ImVec4 kColPaperLabel(0.42f, 0.36f, 0.28f, 1.0f);

constexpr ImGuiWindowFlags kRootFlags =
    ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

std::string upper(const char* text) {
    std::string s(text);
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

void big_text(const char* text, float size, const ImVec4& color) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), size, p, ImGui::GetColorU32(color), text);
    ImGui::Dummy(ImVec2(0.0f, size + 10.0f));
}

void push_button_colors(const ImVec4& base, const ImVec4& hovered, const ImVec4& active, const ImVec4& text) {
    ImGui::PushStyleColor(ImGuiCol_Button, base);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hovered);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
    ImGui::PushStyleColor(ImGuiCol_Text, text);
}

void pop_button_colors() {
    ImGui::PopStyleColor(4);
}

// Identifies what is currently on screen (phase + day + entrant). When this changes, the previously focused ImGui
// item no longer exists and ImGui leaves its stale id as the navigation focus, so D-pad / arrow keys would do
// nothing until the mouse is used. Calling focus_default() right before a widget makes that widget the new focus
// (ImGui's SetKeyboardFocusHere only focuses buttons; it never clicks them).
int screen_key(const game::Game& g) {
    return static_cast<int>(g.phase()) * 1000000 + g.day_index() * 1000 + g.entrant_index();
}

// Default-focus request for the first frame of a new screen.
constexpr int kFocus = 1;            // make the widget the gamepad/keyboard focus target
constexpr int kFocusShowCursor = 2;  // also draw the focus outline right away

void focus_default(int focus) {
    if ((focus & kFocus) == 0) return;
    ImGui::SetKeyboardFocusHere();
    if (focus & kFocusShowCursor) ImGui::SetNavCursorVisible(true);
}

// ---------------------------------------------------------------------------------------------------------------
// Top bar
// ---------------------------------------------------------------------------------------------------------------

void draw_top_bar(const game::Game& g) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(kWidth, kTopBar), ImGui::GetColorU32(kColPanel));
    dl->AddLine(ImVec2(0.0f, kTopBar), ImVec2(kWidth, kTopBar), ImGui::GetColorU32(kColAccent), 2.0f);

    ImFont* font = ImGui::GetFont();
    char buf[192];
    std::snprintf(buf, sizeof buf, "BORDER SHIFT   |   DAY %d   |   %s", g.day().day_number,
                  game::format_date(g.day().date).c_str());
    dl->AddText(font, 27.0f, ImVec2(20.0f, 13.0f), ImGui::GetColorU32(kColText), buf);

    std::snprintf(buf, sizeof buf, "CREDITS  %d", g.credits());
    // Right-align credits so any number of digits keeps a gap after the phase label.
    const float credits_w = font->CalcTextSizeA(27.0f, 10000.0f, 0.0f, buf).x;
    dl->AddText(font, 27.0f, ImVec2(kWidth - 20.0f - credits_w, 13.0f), ImGui::GetColorU32(kColAccent), buf);

    if (g.phase() == game::Phase::Inspection || g.phase() == game::Phase::Feedback) {
        const int secs = static_cast<int>(g.time_left() + 0.999f);
        std::snprintf(buf, sizeof buf, "%02d:%02d", secs / 60, secs % 60);
        const bool low = g.time_left() <= 30.0f;
        const ImVec4& clock_col = low ? kColBad : kColAccent;
        dl->AddText(font, 28.0f, ImVec2(720.0f, 12.0f), ImGui::GetColorU32(clock_col), buf);
        const ImVec2 p0(800.0f, 24.0f), p1(1000.0f, 32.0f);
        dl->AddRectFilled(p0, p1, IM_COL32(0, 0, 0, 130), 3.0f);
        const float x = p0.x + (p1.x - p0.x) * g.shift_fraction();
        if (x > p0.x) dl->AddRectFilled(p0, ImVec2(x, p1.y), ImGui::GetColorU32(clock_col), 3.0f);
    } else if (g.phase() == game::Phase::DayEnd) {
        dl->AddText(font, 27.0f, ImVec2(790.0f, 13.0f), ImGui::GetColorU32(kColMuted), "SHIFT ENDED");
    } else if (g.phase() == game::Phase::DayIntro) {
        dl->AddText(font, 27.0f, ImVec2(790.0f, 13.0f), ImGui::GetColorU32(kColMuted), "BRIEFING");
    } else {
        dl->AddText(font, 27.0f, ImVec2(790.0f, 13.0f), ImGui::GetColorU32(kColMuted), "ALL SHIFTS DONE");
    }
}

// ---------------------------------------------------------------------------------------------------------------
// Day briefing
// ---------------------------------------------------------------------------------------------------------------

void draw_day_intro(game::Game& g, int focus) {
    const game::DayDef& day = g.day();
    const float pw = 920.0f, ph = 642.0f;
    const float px = (kWidth - pw) * 0.5f, py = 62.0f;

    ImGui::SetCursorPos(ImVec2(px, py));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColPanel);
    ImGui::BeginChild("##intro", ImVec2(pw, ph), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor();

    char buf[128];
    std::snprintf(buf, sizeof buf, "DAY %d  -  %s", day.day_number, game::format_date(day.date).c_str());
    big_text(buf, 36.0f, kColAccent);

    ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
    ImGui::TextUnformatted("MORNING BRIEFING AT THE CROSSING");
    ImGui::PopStyleColor();
    ImGui::Separator();

    ImGui::PushStyleColor(ImGuiCol_Text, kColAccent);
    ImGui::TextUnformatted("RULES FOR TODAY");
    ImGui::PopStyleColor();

    // The rules sit in their own scrollable box so the START button below is never overlapped.
    const float reserved_bottom = 78.0f;
    const float box_height = ph - ImGui::GetCursorPosY() - reserved_bottom;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColRulesBg);
    ImGui::BeginChild("##introrules", ImVec2(0.0f, box_height), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor();
    for (int i = 0; i < static_cast<int>(day.rules.size()); ++i) {
        ImGui::PushStyleColor(ImGuiCol_Text, kColAccent);
        ImGui::Text("%d.", i + 1);
        ImGui::PopStyleColor();
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, kColText);
        ImGui::TextWrapped("%s", day.rules[static_cast<std::size_t>(i)].text.c_str());
        ImGui::PopStyleColor();
        ImGui::Spacing();
    }
    ImGui::EndChild();

    const float btn_w = 320.0f, btn_h = 56.0f;
    ImGui::SetCursorPos(ImVec2((pw - btn_w) * 0.5f, ph - btn_h - 14.0f));
    focus_default(focus);
    push_button_colors(kColAccent, ImVec4(1.0f, 0.82f, 0.40f, 1.0f), kColAccentDim, ImVec4(0.08f, 0.07f, 0.05f, 1.0f));
    if (ImGui::Button("START SHIFT", ImVec2(btn_w, btn_h))) g.begin_day();
    pop_button_colors();

    ImGui::EndChild();
}

// ---------------------------------------------------------------------------------------------------------------
// Document "paper" panel
// ---------------------------------------------------------------------------------------------------------------

void paper_row(const char* label, const char* value) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::PushStyleColor(ImGuiCol_Text, kColPaperLabel);
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();
    ImGui::TableSetColumnIndex(1);
    ImGui::PushStyleColor(ImGuiCol_Text, kColInk);
    ImGui::TextUnformatted(value);
    ImGui::PopStyleColor();
}

void draw_document(const game::Document& d) {
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = 366.0f;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColPaper);
    ImGui::PushStyleColor(ImGuiCol_Border, kColPaperBorder);
    ImGui::BeginChild("##paper", ImVec2(w, h), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor(2);
    ImGui::PushStyleColor(ImGuiCol_Text, kColInk);

    const std::string title = upper(game::doc_type_name(d.type));
    big_text(title.c_str(), 34.0f, kColInk);

    if (d.type == game::DocType::Passport) {
        ImGui::PushStyleColor(ImGuiCol_Text, kColPaperLabel);
        ImGui::TextUnformatted(upper(d.country.c_str()).c_str());
        ImGui::PopStyleColor();
    }
    ImGui::Separator();

    if (ImGui::BeginTable("##fields", 2, ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_BordersInnerV |
                                           ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthFixed, 190.0f);
        ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);

        switch (d.type) {
        case game::DocType::Passport:
            paper_row("HOLDER", d.holder.c_str());
            paper_row("COUNTRY", d.country.c_str());
            paper_row("CITY OF ISSUE", d.city.c_str());
            paper_row("ISSUED", game::format_date(d.issued).c_str());
            paper_row("EXPIRES", d.has_expiry ? game::format_date(d.expires).c_str() : "-");
            break;
        case game::DocType::WorkPermit:
            paper_row("HOLDER", d.holder.c_str());
            paper_row("FIELD OF WORK", d.note.c_str());
            paper_row("EXPIRES", d.has_expiry ? game::format_date(d.expires).c_str() : "-");
            break;
        case game::DocType::EntryTicket:
            paper_row("HOLDER", d.holder.c_str());
            paper_row("CLASS", d.note.c_str());
            paper_row("VALID UNTIL", d.has_expiry ? game::format_date(d.expires).c_str() : "-");
            break;
        case game::DocType::IdCard:
            paper_row("HOLDER", d.holder.c_str());
            paper_row("COUNTRY", d.country.c_str());
            paper_row("EXPIRES", d.has_expiry ? game::format_date(d.expires).c_str() : "-");
            break;
        }
        ImGui::EndTable();
    }

    ImGui::PopStyleColor();  // text colour
    ImGui::EndChild();
}

// ---------------------------------------------------------------------------------------------------------------
// Inspection desk (also drawn, disabled, behind the feedback card)
// ---------------------------------------------------------------------------------------------------------------

void draw_inspection(game::Game& g, State& st, bool interactive, int focus, game::Decision& decision_out) {
    const game::Entrant* entrant = g.current();
    if (!entrant) return;

    const int doc_count = static_cast<int>(entrant->docs.size());
    if (st.selected_doc >= doc_count) st.selected_doc = 0;
    if (st.selected_doc < 0) st.selected_doc = 0;

    ImGui::BeginDisabled(!interactive);

    // ---- Left: entrant and documents ----
    ImGui::SetCursorPos(ImVec2(16.0f, 68.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColPanel);
    ImGui::BeginChild("##booth", ImVec2(824.0f, 636.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor();

    ImGui::PushStyleColor(ImGuiCol_Text, kColAccent);
    ImGui::Text("ENTRANT %d OF %d", g.entrant_index() + 1, g.entrant_count());
    ImGui::PopStyleColor();

    ImGui::PushStyleColor(ImGuiCol_Text, kColText);
    ImGui::Text("%s   -   %s   -   %s", entrant->name.c_str(), entrant->country.c_str(),
                game::purpose_name(entrant->purpose));
    ImGui::PopStyleColor();

    ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
    ImGui::TextWrapped("\"%s\"", entrant->dialogue.c_str());
    ImGui::PopStyleColor();

    ImGui::Spacing();

    if (doc_count == 0) {
        ImGui::TextUnformatted("No documents presented.");
    } else {
        for (int i = 0; i < doc_count; ++i) {
            if (i > 0) ImGui::SameLine();
            const bool selected = (i == st.selected_doc);
            if (selected) {
                ImGui::PushStyleColor(ImGuiCol_Button, kColAccent);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kColAccent);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, kColAccent);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.07f, 0.05f, 1.0f));
            }
            char label[96];
            std::snprintf(label, sizeof label, "%s##doc%d", game::doc_type_name(entrant->docs[static_cast<std::size_t>(i)].type), i);
            // Default focus: the first document tab (pressing A on it cannot stamp anything by accident).
            if (i == 0) focus_default(focus);
            if (ImGui::Button(label, ImVec2(0.0f, 42.0f))) st.selected_doc = i;
            if (selected) ImGui::PopStyleColor(4);
        }
        ImGui::Spacing();
        draw_document(entrant->docs[static_cast<std::size_t>(st.selected_doc)]);
    }

    ImGui::EndChild();

    // ---- Right: rulebook and stamps ----
    ImGui::SetCursorPos(ImVec2(856.0f, 68.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColPanel);
    ImGui::BeginChild("##side", ImVec2(408.0f, 636.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor();

    ImGui::PushStyleColor(ImGuiCol_Text, kColAccent);
    ImGui::TextUnformatted("RULEBOOK");
    ImGui::PopStyleColor();
    ImGui::Separator();

    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColRulesBg);
    ImGui::BeginChild("##rules", ImVec2(0.0f, 396.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor();
    // Tight vertical spacing so a full day of seven rules fits without scrolling (the console has no mouse wheel
    // and text-only lines cannot receive gamepad focus, so a scrolled-out rule would be unreadable there).
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 3.0f));
    const auto& rules = g.day().rules;
    for (int i = 0; i < static_cast<int>(rules.size()); ++i) {
        ImGui::PushStyleColor(ImGuiCol_Text, kColAccent);
        ImGui::Text("%d.", i + 1);
        ImGui::PopStyleColor();
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, kColText);
        ImGui::TextWrapped("%s", rules[static_cast<std::size_t>(i)].text.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::PopStyleVar();
    ImGui::EndChild();

    ImGui::Spacing();
    const float half = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
    if (doc_count == 0) focus_default(focus);  // no tabs to land on, so APPROVE is the default
    push_button_colors(kColGood, kColGoodHover, kColGoodActive, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    if (ImGui::Button("APPROVE", ImVec2(half, 64.0f))) decision_out = game::Decision::Approve;
    pop_button_colors();
    ImGui::SameLine(0.0f, 8.0f);
    push_button_colors(kColBad, kColBadHover, kColBadActive, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    if (ImGui::Button("DENY", ImVec2(half, 64.0f))) decision_out = game::Decision::Deny;
    pop_button_colors();

    ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
    ImGui::TextWrapped("%s", st.controls_hint.c_str());
    ImGui::PopStyleColor();

    ImGui::EndChild();

    ImGui::EndDisabled();
}

// ---------------------------------------------------------------------------------------------------------------
// Feedback card after a stamp
// ---------------------------------------------------------------------------------------------------------------

void draw_feedback(game::Game& g, int focus) {
    const game::Outcome& out = g.last_outcome();
    const bool approved = out.given == game::Decision::Approve;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(kWidth, kHeight), IM_COL32(0, 0, 0, 160));

    const float pw = 780.0f, ph = 420.0f;
    ImGui::SetCursorPos(ImVec2((kWidth - pw) * 0.5f, 150.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColPanel);
    ImGui::PushStyleColor(ImGuiCol_Border, kColAccent);
    ImGui::BeginChild("##feedback", ImVec2(pw, ph), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor(2);

    char buf[128];
    std::snprintf(buf, sizeof buf, "ENTRY %s", approved ? "APPROVED" : "REFUSED");
    big_text(buf, 38.0f, approved ? kColGoodHover : kColBadHover);

    ImGui::PushStyleColor(ImGuiCol_Text, out.is_correct ? kColGoodHover : kColBadHover);
    ImGui::Text("%s   (%+d credits)", out.is_correct ? "CORRECT" : "MISTAKE", out.credits_delta);
    ImGui::PopStyleColor();
    ImGui::Separator();

    if (out.violations.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, kColText);
        ImGui::TextWrapped("No rule was broken. The entrant should have been approved.");
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
        ImGui::TextUnformatted(out.correct == game::Decision::Deny
                                   ? "A correct decision here is DENY. Violations found:"
                                   : "A correct decision here is DENY. Violations found:");
        ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text, kColText);
        for (const std::string& violation : out.violations) {
            ImGui::BulletText("%s", violation.c_str());
        }
        ImGui::PopStyleColor();
    }

    const float btn_w = 320.0f, btn_h = 56.0f;
    ImGui::SetCursorPos(ImVec2((pw - btn_w) * 0.5f, ph - btn_h - 16.0f));
    const bool more = g.entrant_index() + 1 < g.entrant_count();
    focus_default(focus);
    push_button_colors(kColAccent, ImVec4(1.0f, 0.82f, 0.40f, 1.0f), kColAccentDim, ImVec4(0.08f, 0.07f, 0.05f, 1.0f));
    const bool next = ImGui::Button(more ? "NEXT ENTRANT" : "END OF SHIFT", ImVec2(btn_w, btn_h));
    pop_button_colors();

    ImGui::EndChild();

    if (next) g.advance();
}

// ---------------------------------------------------------------------------------------------------------------
// Day summary and game over
// ---------------------------------------------------------------------------------------------------------------

void summary_line(const char* label, const std::string& value) {
    ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();
    ImGui::SameLine(300.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, kColText);
    ImGui::TextUnformatted(value.c_str());
    ImGui::PopStyleColor();
}

void draw_day_end(game::Game& g, int focus) {
    const float pw = 760.0f, ph = 430.0f;
    ImGui::SetCursorPos(ImVec2((kWidth - pw) * 0.5f, 130.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColPanel);
    ImGui::BeginChild("##dayend", ImVec2(pw, ph), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor();

    char buf[128];
    std::snprintf(buf, sizeof buf, "SHIFT OVER  -  DAY %d", g.day().day_number);
    big_text(buf, 36.0f, kColAccent);

    const game::Stats& s = g.day_stats();
    char credits_buf[32];
    std::snprintf(credits_buf, sizeof credits_buf, "%+d", s.credits_earned);

    ImGui::Separator();
    summary_line("Entrants processed", std::to_string(s.processed));
    summary_line("Correct decisions", std::to_string(s.correct));
    summary_line("Mistakes", std::to_string(s.wrong));
    summary_line("Credits earned today", credits_buf);
    summary_line("Total credits", std::to_string(g.credits()));
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
    ImGui::TextWrapped("A new briefing is waiting. Read the rulebook carefully: rules can change between days.");
    ImGui::PopStyleColor();

    const float btn_w = 320.0f, btn_h = 56.0f;
    ImGui::SetCursorPos(ImVec2((pw - btn_w) * 0.5f, ph - btn_h - 16.0f));
    const bool last_day = g.day_index() + 1 >= g.day_count();
    focus_default(focus);
    push_button_colors(kColAccent, ImVec4(1.0f, 0.82f, 0.40f, 1.0f), kColAccentDim, ImVec4(0.08f, 0.07f, 0.05f, 1.0f));
    const bool next = ImGui::Button(last_day ? "FINISH" : "NEXT DAY", ImVec2(btn_w, btn_h));
    pop_button_colors();

    ImGui::EndChild();

    if (next) g.advance();
}

void draw_finished(game::Game& g, State& st, int focus) {
    const float pw = 760.0f, ph = 470.0f;
    ImGui::SetCursorPos(ImVec2((kWidth - pw) * 0.5f, 120.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColPanel);
    ImGui::BeginChild("##finished", ImVec2(pw, ph), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
    ImGui::PopStyleColor();

    big_text("ALL SHIFTS COMPLETE", 38.0f, kColAccent);

    const game::Stats& s = g.total_stats();
    char credits_buf[32];
    std::snprintf(credits_buf, sizeof credits_buf, "%+d", s.credits_earned);

    ImGui::Separator();
    summary_line("Entrants processed", std::to_string(s.processed));
    summary_line("Correct decisions", std::to_string(s.correct));
    summary_line("Mistakes", std::to_string(s.wrong));
    summary_line("Credits earned", credits_buf);
    summary_line("Final credits", std::to_string(g.credits()));
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
    ImGui::TextWrapped("Thanks for playing the prototype. Add days, new documents and new rules in game/content.cpp.");
    ImGui::PopStyleColor();

    const float btn_w = 320.0f, btn_h = 56.0f;
    ImGui::SetCursorPos(ImVec2((pw - btn_w) * 0.5f, ph - btn_h - 16.0f));
    focus_default(focus);
    push_button_colors(kColAccent, ImVec4(1.0f, 0.82f, 0.40f, 1.0f), kColAccentDim, ImVec4(0.08f, 0.07f, 0.05f, 1.0f));
    const bool again = ImGui::Button("PLAY AGAIN", ImVec2(btn_w, btn_h));
    pop_button_colors();

    ImGui::EndChild();

    if (again) {
        st.day_seen = -1;
        st.entrant_seen = -1;
        st.selected_doc = 0;
        g.restart();
    }
}

}  // namespace

void apply_style() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.FontSizeBase = 21.0f;
    s.WindowRounding = 0.0f;
    s.ChildRounding = 4.0f;
    s.FrameRounding = 3.0f;
    s.GrabRounding = 3.0f;
    s.WindowBorderSize = 0.0f;
    s.ChildBorderSize = 1.0f;
    s.FramePadding = ImVec2(12.0f, 9.0f);
    s.ItemSpacing = ImVec2(10.0f, 8.0f);
    s.ScrollbarSize = 14.0f;

    s.Colors[ImGuiCol_WindowBg] = kColBg;
    s.Colors[ImGuiCol_ChildBg] = kColPanel;
    s.Colors[ImGuiCol_Border] = ImVec4(0.22f, 0.26f, 0.33f, 1.0f);
    s.Colors[ImGuiCol_Text] = kColText;
    s.Colors[ImGuiCol_Button] = ImVec4(0.18f, 0.22f, 0.30f, 1.0f);
    s.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.26f, 0.31f, 0.42f, 1.0f);
    s.Colors[ImGuiCol_ButtonActive] = ImVec4(0.32f, 0.38f, 0.50f, 1.0f);
    s.Colors[ImGuiCol_Separator] = ImVec4(0.22f, 0.26f, 0.33f, 1.0f);
    s.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.07f, 0.08f, 0.11f, 1.0f);
    s.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.24f, 0.28f, 0.36f, 1.0f);
    s.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.32f, 0.37f, 0.47f, 1.0f);
    s.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.40f, 0.46f, 0.58f, 1.0f);
    s.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.45f, 0.40f, 0.32f, 0.55f);
    s.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.45f, 0.40f, 0.32f, 0.28f);
}

void draw(game::Game& g, State& st) {
    // Reset per-entrant UI state when the day or the entrant changes.
    if (st.day_seen != g.day_index()) {
        st.day_seen = g.day_index();
        st.entrant_seen = -1;
        st.selected_doc = 0;
    }
    if (st.entrant_seen != g.entrant_index()) {
        st.entrant_seen = g.entrant_index();
        st.selected_doc = 0;
    }

    // On the first frame of every new screen (briefing, each entrant, feedback card, day end, ending) give
    // gamepad/keyboard users a visible starting focus. The outline is only shown when navigation was already in
    // use (or on the very first screen at launch), so clicking with a mouse keeps the plain mouse-only look.
    const int screen = screen_key(g);
    int focus = 0;
    if (st.nav_screen != screen) {
        const bool nav_cursor_in_use = st.nav_screen < 0 || ImGui::GetIO().NavVisible;
        focus = kFocus | (nav_cursor_in_use ? kFocusShowCursor : 0);
        st.nav_screen = screen;
    }

    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(kWidth, kHeight));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##root", nullptr, kRootFlags);
    ImGui::PopStyleVar(2);

    draw_top_bar(g);

    game::Decision decision = game::Decision::None;
    switch (g.phase()) {
    case game::Phase::DayIntro:
        draw_day_intro(g, focus);
        break;
    case game::Phase::Inspection:
        draw_inspection(g, st, true, focus, decision);
        break;
    case game::Phase::Feedback:
        draw_inspection(g, st, false, 0, decision);
        draw_feedback(g, focus);
        break;
    case game::Phase::DayEnd:
        draw_day_end(g, focus);
        break;
    case game::Phase::Finished:
        draw_finished(g, st, focus);
        break;
    }

    ImGui::End();

    // Apply the stamp only after all ImGui calls for this frame have balanced their stacks.
    if (g.phase() == game::Phase::Inspection && decision != game::Decision::None) {
        g.stamp(decision);
    }
}

}  // namespace ui
