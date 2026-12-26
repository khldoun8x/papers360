// Papers360 Xbox 360 platform layer (xsdk GPU + imgui-xenon backend).
// All game rules live in game/, all UI drawing lives in ui/; this file only feeds input and time.
// The 360 reads controller 1 through xsdk; Menu/Back returns to the dashboard.

#include "imgui.h"
#include "imgui_impl_xsdk.h"

#include "game/content.h"
#include "game/game.h"
#include "ui/ui.h"

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/splash.h"

#include <time.h>

namespace {

constexpr uint32_t kSplashMs = 1500;
// The Guide's first opening held a frame up (xsdk docs, HARDWARE.md).
constexpr uint32_t kBeginTimeoutMs = 5000;
constexpr uint32_t kBuffers = 2;
constexpr uint32_t kSwapInterval = 1;
// Background colour passed to the eDRAM resolve (0xAARRGGBB).
constexpr uint32_t kClearArgb = 0xFF0E1017;

double now_seconds() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) / 1000000000.0;
}

}  // namespace

int main() {
    xsdk_log_write("border shift: starting");

    const NTSTATUS splash = xsdk_splash_show(kSplashMs);
    if (!NT_SUCCESS(splash))
        xsdk_log_write("border shift: xsdk_splash_show failed: 0x%08X", static_cast<unsigned>(splash));

    NTSTATUS status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("border shift: xsdk_gpu_open failed: 0x%08X", static_cast<unsigned>(status));
        return 1;
    }

    uint32_t width = 0, height = 0;
    status = xsdk_present_open(XSDK_DISPLAY_720P, kBuffers, kSwapInterval, &width, &height);
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("border shift: xsdk_present_open failed: 0x%08X", static_cast<unsigned>(status));
        xsdk_gpu_close();
        return 1;
    }
    xsdk_log_write("border shift: display is %ux%u", static_cast<unsigned>(width), static_cast<unsigned>(height));

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.IniFilename = nullptr;
    ui::apply_style();

    if (!ImGui_ImplXsdk_Init()) {
        xsdk_log_write("border shift: ImGui_ImplXsdk_Init failed");
        ImGui::DestroyContext();
        xsdk_present_close();
        xsdk_gpu_close();
        return 1;
    }

    game::Game game(game::make_days());
    ui::State state;
    state.controls_hint = "D-pad or left stick: choose.   A: confirm.   Back: quit to dashboard.";

    double last = now_seconds();
    for (;;) {
        // Read controller 1 ourselves so Back can end the title, and hand the state to ImGui for navigation.
        INPUT_STATE input = {};
        if (XamInputGetState(0, 0, &input) == ERROR_SUCCESS) {
            if (input.gamepad.buttons & INPUT_GAMEPAD_BACK) break;
            ImGui_ImplXsdk_ProcessGamepad(&input.gamepad);
        }

        ImGui_ImplXsdk_NewFrame(width, height);
        ImGui::NewFrame();

        const double now = now_seconds();
        float dt = static_cast<float>(now - last);
        last = now;
        if (dt < 0.0f) dt = 0.0f;
        if (dt > 0.1f) dt = 0.1f;
        game.tick(dt);

        ui::draw(game, state);
        ImGui::Render();

        uint32_t address = 0;
        status = xsdk_present_begin(&address, kBeginTimeoutMs);
        if (!NT_SUCCESS(status)) {
            xsdk_log_write("border shift: xsdk_present_begin failed: 0x%08X", static_cast<unsigned>(status));
            break;
        }
        xsdk_gpu_set_target(width, height);
        ImGui_ImplXsdk_RenderDrawData(ImGui::GetDrawData());
        // Resolve copies eDRAM into the front buffer and clears eDRAM for the next frame.
        xsdk_gpu_resolve(address, width, height, kClearArgb);
        xsdk_present_end();
    }

    ImGui_ImplXsdk_Shutdown();
    ImGui::DestroyContext();
    xsdk_present_close();
    status = xsdk_gpu_close();
    if (!NT_SUCCESS(status))
        xsdk_log_write("border shift: xsdk_gpu_close failed: 0x%08X", static_cast<unsigned>(status));
    xsdk_log_write("border shift: exit");
    return 0;
}
