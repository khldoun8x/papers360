// Shared Dear ImGui presentation for Papers360: used unchanged by the PC build and the Xbox 360 build.
#pragma once

#include <string>

namespace game {
class Game;
}

namespace ui {

struct State {
    // Text shown under the stamp buttons, e.g. mouse controls on PC or gamepad controls on the console.
    std::string controls_hint;
    // Internal: reset when the day or the entrant changes.
    int day_seen = -1;
    int entrant_seen = -1;
    int selected_doc = 0;
    // Internal: identifies the visible screen, used to move gamepad/keyboard focus to its default button.
    int nav_screen = -1;
};

// Sets the ImGui style shared by both platforms (font size, colours, spacing). Call once after ImGui::CreateContext().
void apply_style();

// Draws one frame of the whole game UI. Call between ImGui::NewFrame() and ImGui::Render().
void draw(game::Game& game, State& state);

}  // namespace ui
