// PC-only scripted smoke test (enabled by setting the environment variable PAPERS360_AUTOTEST=<output folder>).
// It injects mouse events straight into ImGui's IO and saves BMP screenshots of the rendered frame, so the
// whole game loop can be exercised without touching the real mouse or needing a person at the keyboard.
#pragma once

#include <string>

struct SDL_Renderer;

namespace autotest {

class Runner {
public:
    Runner();
    ~Runner();

    bool active() const { return active_; }

    // Inject input for this frame. Call before ImGui::NewFrame() (after the backends' NewFrame calls).
    void pre_frame(int frame);

    // Save any screenshot due after this frame was drawn. Call after the renderer got the ImGui draw data.
    void post_render(int frame, SDL_Renderer* renderer);

    // True on frames where a screenshot has to be taken (other frames can skip SDL drawing/presenting).
    bool shot_due(int frame) const;

    // True once the script has finished; the main loop should then exit.
    bool finished(int frame) const { return active_ && frame >= last_frame_; }

private:
    struct Impl;
    Impl* impl_;
    bool active_ = false;
    int last_frame_ = 0;
};

}  // namespace autotest
