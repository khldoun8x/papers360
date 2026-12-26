cmake_minimum_required(VERSION 3.25)
project(papers360 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(PAPERS360_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")

# ---------------------------------------------------------------------------------------------------------------
# Shared, platform-independent code
# ---------------------------------------------------------------------------------------------------------------

add_library(papers360_game STATIC
    game/game.cpp
    game/content.cpp)
target_include_directories(papers360_game PUBLIC "${PAPERS360_ROOT}")
target_compile_options(papers360_game PRIVATE -Wall -Wextra -Werror)

# Tiny self-contained logic tests (no framework, no ImGui needed). Build target: papers360_test.
add_executable(papers360_test game/tests/test_game.cpp)
target_link_libraries(papers360_test PRIVATE papers360_game)

# ---------------------------------------------------------------------------------------------------------------
# Platform branches: xsdk.cmake sets XSDK for the Xbox 360; anything else is the PC (SDL3 + SDL_Renderer).
# ---------------------------------------------------------------------------------------------------------------

if(XSDK)
    # Xbox 360 build. Configure with:
    #   cmake -S . -B build-360 -G Ninja -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo
    message(STATUS "Papers360: building the Xbox 360 target (xsdk)")

    add_library(imgui STATIC
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp")
    target_include_directories(imgui PUBLIC "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
    # ImGui's default shell function calls fork()/execvp(), which the console does not have.
    target_compile_definitions(imgui PUBLIC IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)

    add_library(papers360_ui STATIC ui/ui.cpp)
    target_include_directories(papers360_ui PUBLIC "${PAPERS360_ROOT}" "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
    target_link_libraries(papers360_ui PUBLIC papers360_game imgui)
    target_compile_options(papers360_ui PRIVATE -Wall -Wextra -Werror)

    # Target named "default" so xsdk_add_xex writes default.xex, which Aurora launches from its own folder.
    add_executable(default x360/main.cpp "${IMGUI_DIR}/backends/imgui_impl_xsdk.cpp")
    target_link_libraries(default PRIVATE papers360_ui)
    target_compile_options(default PRIVATE -Wall -Wextra -Werror)

    xsdk_add_xex(default TITLE_ID 0x58535031 NAME "Border Shift")
else()
    message(STATUS "Papers360: building the PC target (SDL3)")

    find_package(SDL3 CONFIG REQUIRED)

    add_library(imgui STATIC
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp")
    target_include_directories(imgui PUBLIC "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
    target_link_libraries(imgui PUBLIC SDL3::SDL3)

    add_library(papers360_ui STATIC ui/ui.cpp)
    target_include_directories(papers360_ui PUBLIC "${PAPERS360_ROOT}" "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
    target_link_libraries(papers360_ui PUBLIC papers360_game imgui)
    if(MINGW)
        target_compile_options(papers360_ui PRIVATE -Wall -Wextra -Werror)
    endif()

    add_executable(papers360 pc/main.cpp pc/autotest.cpp)
    target_link_libraries(papers360 PRIVATE papers360_ui SDL3::SDL3)
    if(MINGW)
        target_compile_options(papers360 PRIVATE -Wall -Wextra -Werror)
        # GUI subsystem on Windows so no console window opens behind the game.
        set_target_properties(papers360 PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()
endif()
