#include "pc/autotest.h"

#include "imgui.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace autotest {
namespace {

enum class Kind { Click, Shot, Key };

struct Step {
    int frame;
    Kind kind;
    float x, y;   // Click: client coordinates.
    std::string name;
    ImGuiKey key = ImGuiKey_None;  // Key: which key to press (held for 2 frames).
};

// Script A ("mouse", the default): a full playthrough driven by clicks, with screenshots along the way.
// Day 1 all correct (Approve, Approve, Deny, Deny, Deny, Approve), Day 2 all correct
// (Approve, Deny, Deny, Approve, Deny, Approve), then the summary, the ending and Play Again.
constexpr int kMouseEndFrame = 640;
const Step kMouseSteps[] = {
    {8, Kind::Shot, 0, 0, "00-intro"},
    {14, Kind::Click, 648, 657, {}},    // START SHIFT (day 1)
    {28, Kind::Shot, 0, 0, "01-inspection"},
    {34, Kind::Click, 960, 550, {}},    // APPROVE (Anna)
    {48, Kind::Shot, 0, 0, "02-feedback-approve"},
    {54, Kind::Click, 648, 528, {}},    // NEXT ENTRANT
    {68, Kind::Shot, 0, 0, "03-entrant2"},
    {74, Kind::Click, 213, 194, {}},    // Work permit tab
    {86, Kind::Shot, 0, 0, "04-entrant2-permit"},
    {92, Kind::Click, 960, 550, {}},    // APPROVE (Tomasz)
    {106, Kind::Shot, 0, 0, "05-feedback-approve2"},
    {112, Kind::Click, 648, 528, {}},   // NEXT ENTRANT
    {126, Kind::Shot, 0, 0, "06-entrant3"},
    {132, Kind::Click, 1160, 550, {}},  // DENY (Elena)
    {146, Kind::Shot, 0, 0, "07-feedback-deny"},
    {152, Kind::Click, 648, 528, {}},   // NEXT ENTRANT
    {166, Kind::Shot, 0, 0, "08-entrant4"},
    {172, Kind::Click, 1160, 550, {}},  // DENY (Marek N.)
    {186, Kind::Shot, 0, 0, "09-feedback-deny2"},
    {192, Kind::Click, 648, 528, {}},   // NEXT ENTRANT
    {206, Kind::Shot, 0, 0, "10-entrant5"},
    {212, Kind::Click, 1160, 550, {}},  // DENY (Ivana)
    {226, Kind::Shot, 0, 0, "11-feedback-deny3"},
    {232, Kind::Click, 648, 528, {}},   // NEXT ENTRANT
    {246, Kind::Shot, 0, 0, "12-entrant6"},
    {252, Kind::Click, 960, 550, {}},   // APPROVE (Jonas)
    {266, Kind::Shot, 0, 0, "13-feedback-last"},
    {272, Kind::Click, 648, 528, {}},   // END OF SHIFT
    {286, Kind::Shot, 0, 0, "14-day1-end"},
    {292, Kind::Click, 648, 524, {}},   // NEXT DAY
    {306, Kind::Shot, 0, 0, "15-day2-intro"},
    {312, Kind::Click, 648, 657, {}},   // START SHIFT (day 2)
    {326, Kind::Shot, 0, 0, "16-day2-inspection"},
    {332, Kind::Click, 210, 194, {}},   // Entry ticket tab
    {346, Kind::Shot, 0, 0, "17-day2-ticket"},
    {352, Kind::Click, 960, 550, {}},   // APPROVE (Anna)
    {366, Kind::Click, 648, 528, {}},   // next
    {380, Kind::Click, 1160, 550, {}},  // DENY (Tomasz: no ticket)
    {394, Kind::Click, 648, 528, {}},   // next
    {408, Kind::Click, 1160, 550, {}},  // DENY (Jonas: Port Alma)
    {422, Kind::Click, 648, 528, {}},   // next
    {436, Kind::Click, 960, 550, {}},   // APPROVE (Klara)
    {450, Kind::Click, 648, 528, {}},   // next
    {464, Kind::Click, 1160, 550, {}},  // DENY (Marek N.: ticket name)
    {478, Kind::Click, 648, 528, {}},   // next
    {492, Kind::Click, 960, 550, {}},   // APPROVE (Dario)
    {506, Kind::Shot, 0, 0, "18-day2-feedback-last"},
    {512, Kind::Click, 648, 528, {}},   // END OF SHIFT
    {526, Kind::Shot, 0, 0, "19-day2-end"},
    {532, Kind::Click, 648, 524, {}},   // FINISH
    {546, Kind::Shot, 0, 0, "20-finished"},
    {552, Kind::Click, 648, 554, {}},   // PLAY AGAIN
    {566, Kind::Shot, 0, 0, "21-restarted"},
};

// Script B ("nav"): a full playthrough using ONLY gamepad / keyboard navigation (D-pad + A), which is how the
// game is played on the Xbox 360. Every screen opens with a default focus drawn by ImGui's navigation cursor:
//   briefing -> START SHIFT, inspection -> first document tab, feedback -> NEXT ENTRANT / END OF SHIFT,
//   day summary -> NEXT DAY / FINISH, ending -> PLAY AGAIN.
// From a document tab, Down reaches APPROVE, and Right moves APPROVE -> DENY (or tab 0 -> tab 1).
std::vector<Step> make_nav_steps() {
    std::vector<Step> steps;
    auto shot = [&](int frame, const std::string& name) {
        steps.push_back(Step{frame, Kind::Shot, 0.0f, 0.0f, name});
    };
    auto tap = [&](int frame, ImGuiKey key) {
        steps.push_back(Step{frame, Kind::Key, 0.0f, 0.0f, {}, key});
    };
    const ImGuiKey down = ImGuiKey_GamepadDpadDown;
    const ImGuiKey right = ImGuiKey_GamepadDpadRight;
    const ImGuiKey a = ImGuiKey_GamepadFaceDown;

    // An entrant with `tabs` document tabs, where the decision is made with APPROVE (`deny` false) or DENY.
    // Optionally presses Right + A first to open the second tab (only for two-tab entrants).
    auto inspect = [&](int f, const std::string& tag, int tabs, bool deny, bool second_tab) {
        shot(f, tag + "-tab");  // first tab focused on arrival
        int t = f + 6;
        if (second_tab) {
            tap(t, right);          // move focus to the second tab
            t += 6;
            tap(t, a);              // open it
            t += 6;
            shot(t, tag + "-tab2");
            t += 6;
        }
        (void)tabs;
        tap(t, down);               // move focus to APPROVE
        t += 6;
        if (deny) {
            tap(t, right);          // move focus to DENY
            t += 6;
        }
        shot(t, tag + (deny ? "-deny" : "-approve"));
        t += 6;
        tap(t, a);                  // stamp -> feedback card opens with NEXT ENTRANT focused
        t += 6;
        shot(t, tag + "-feedback");
        t += 6;
        tap(t, a);                  // next entrant / end of shift
        return t + 6;
    };

    // ---- Day 1 ----
    shot(10, "n00-intro");
    tap(16, a);                     // START SHIFT
    int f = 26;
    f = inspect(f, "n01-d1e1", 1, false, false);   // Anna: approve
    f = inspect(f, "n02-d1e2", 2, false, true);    // Tomasz: open Work permit tab, approve
    f = inspect(f, "n03-d1e3", 1, true, false);    // Elena: deny (Ostmark)
    f = inspect(f, "n04-d1e4", 1, true, false);    // Marek Novak: deny (work permit missing)
    f = inspect(f, "n05-d1e5", 1, true, false);    // Ivana: deny (passport expired)
    // Last entrant of day 1: feedback button says END OF SHIFT.
    shot(f, "n06-d1e6-tab");
    tap(f + 6, down);
    shot(f + 12, "n06-d1e6-approve");
    tap(f + 18, a);
    shot(f + 24, "n06-d1e6-feedback");
    tap(f + 30, a);                 // END OF SHIFT
    shot(f + 42, "n07-day1-end");   // NEXT DAY focused
    f += 48;
    tap(f, a);                      // NEXT DAY
    f += 14;
    shot(f, "n08-day2-intro");      // START SHIFT focused
    tap(f + 6, a);
    f += 22;

    // ---- Day 2 ----
    f = inspect(f, "n09-d2e1", 2, false, true);    // Anna: open Entry ticket tab, approve
    f = inspect(f, "n10-d2e2", 2, true, false);    // Tomasz: deny (no entry ticket)
    f = inspect(f, "n11-d2e3", 1, true, false);    // Jonas: deny (Port Alma)
    f = inspect(f, "n12-d2e4", 1, false, false);   // Klara: approve
    f = inspect(f, "n13-d2e5", 3, true, false);    // Marek Novak: deny (ticket name mismatch)
    // Last entrant of day 2: Dario, approve, then END OF SHIFT.
    shot(f, "n14-d2e6-tab");
    tap(f + 6, down);
    shot(f + 18, "n14-d2e6-approve");
    tap(f + 24, a);
    tap(f + 30, a);                 // END OF SHIFT
    shot(f + 42, "n15-day2-end");   // FINISH focused
    f += 48;
    tap(f, a);                      // FINISH
    shot(f + 14, "n16-finished");   // PLAY AGAIN focused
    tap(f + 20, a);                 // PLAY AGAIN
    shot(f + 34, "n17-restarted");  // day 1 briefing again, START SHIFT focused
    return steps;
}

}  // namespace

struct Runner::Impl {
    std::string dir;
    float mouse_x = 0.0f;
    float mouse_y = 0.0f;
    std::vector<Step> steps;
    bool nav_mode = false;
    int last_frame = 0;
};

Runner::Runner() : impl_(new Impl) {
    const char* env = std::getenv("PAPERS360_AUTOTEST");
    if (env == nullptr || env[0] == '\0') return;
    active_ = true;
    impl_->dir = env;
    const char* mode = std::getenv("PAPERS360_AUTOTEST_MODE");
    impl_->nav_mode = (mode != nullptr && std::strcmp(mode, "nav") == 0);
    if (impl_->nav_mode) {
        impl_->steps = make_nav_steps();
        for (const Step& s : impl_->steps) impl_->last_frame = std::max(impl_->last_frame, s.frame);
        impl_->last_frame += 4;
    } else {
        impl_->steps.assign(std::begin(kMouseSteps), std::end(kMouseSteps));
        impl_->last_frame = kMouseEndFrame;
    }
    last_frame_ = impl_->last_frame;
    SDL_Log("autotest: %s script, writing screenshots to %s", impl_->nav_mode ? "nav" : "mouse", impl_->dir.c_str());
}

Runner::~Runner() {
    delete impl_;
}

void Runner::pre_frame(int frame) {
    if (!active_) return;
    ImGuiIO& io = ImGui::GetIO();
    if (!impl_->nav_mode) {
        // The SDL3 backend may ask ImGui for the real OS cursor position during ImGui_ImplSDL3_NewFrame();
        // re-assert our virtual cursor after it, every frame, so those events never override it.
        io.AddMousePosEvent(impl_->mouse_x, impl_->mouse_y);
    } else {
        // On the console imgui_impl_xsdk sets this because controller 1 always exists; on a PC with no pad
        // plugged in the SDL3 backend leaves it clear, and ImGui ignores gamepad keys without it.
        io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
    }
    for (const Step& s : impl_->steps) {
        const int f = s.frame;
        if (s.kind == Kind::Click) {
            if (frame == f) {
                impl_->mouse_x = s.x;
                impl_->mouse_y = s.y;
                io.AddMousePosEvent(s.x, s.y);
                io.AddMouseButtonEvent(0, true);
            } else if (frame == f + 1) {
                io.AddMouseButtonEvent(0, false);
            }
        } else if (s.kind == Kind::Key) {
            if (frame == f) {
                io.AddKeyEvent(s.key, true);
            } else if (frame == f + 2) {
                io.AddKeyEvent(s.key, false);
            }
        }
    }
}

bool Runner::shot_due(int frame) const {
    if (!active_) return false;
    for (const Step& s : impl_->steps) {
        if (s.kind == Kind::Shot && s.frame == frame) return true;
    }
    return false;
}

void Runner::post_render(int frame, SDL_Renderer* renderer) {
    if (!active_) return;
    for (const Step& s : impl_->steps) {
        if (s.kind != Kind::Shot || s.frame != frame) continue;
        SDL_Surface* surface = SDL_RenderReadPixels(renderer, nullptr);
        if (!surface) {
            SDL_Log("autotest: SDL_RenderReadPixels failed: %s", SDL_GetError());
            return;
        }
        const std::string path = impl_->dir + "/" + s.name + ".bmp";
        if (!SDL_SaveBMP(surface, path.c_str()))
            SDL_Log("autotest: SDL_SaveBMP(%s) failed: %s", path.c_str(), SDL_GetError());
        else
            SDL_Log("autotest: saved %s", path.c_str());
        SDL_DestroySurface(surface);
    }
}

}  // namespace autotest
