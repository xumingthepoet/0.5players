#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <iostream>
#include <cassert>
#include <cstring>
#include <fstream>
#include <sstream>
#include <cstdint>
#include <unordered_set>
#include <array>
#include <algorithm>
#include <deque>
#ifdef MACOS_APP
#include <cstdlib>
#include <filesystem>
#endif

#include "common.cpp"
#include "serialization.cpp"
#include "power.cpp"
#include "update.cpp"
#include "render.cpp"

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_WINDOW_MAXIMIZED);
    InitWindow(1500, 1000, "hello world");

    World w;
#ifdef MACOS_APP
    // Finder can launch the app from any working directory. Keep user files
    // outside the signed bundle so they survive updates.
    namespace fs = std::filesystem;
    fs::path resources = fs::path(GetApplicationDirectory()) / "../Resources";
    const char *home = std::getenv("HOME");
    if (!home || !ChangeDirectory(resources.c_str())) {
        TraceLog(LOG_ERROR, "Cannot locate the home directory or game resources");
        return 1;
    }
    fs::path data = fs::path(home) / "Library/Application Support/0.5players";
    std::error_code error;
    fs::create_directories(data, error);
    if (error) TraceLog(LOG_WARNING, "Cannot create %s", data.c_str());
    w.save_file_path = data / "save.bin";
    w.replays_file_path = data / "replays.bin";
    fs::copy_file("assets/replays.bin", w.replays_file_path, fs::copy_options::skip_existing, error);
    if (error) TraceLog(LOG_WARNING, "Cannot copy the default replays");
#endif
    if (!w.load_from_file("assets/level.bin", false))
    {
        w.clear_grid({10, 10});
        w.editor.on = true;
    }
    w.load_replays_from_file();
    w.init_finish();
    render_init(w);

    double active_until = GetTime() + .5;
    while (true) {
        BeginDrawing();
        SetWindowTitle(TextFormat("fps: %d", GetFPS()));

        update(w);
        render(w);

        // Leave time for the wire and gate animations to finish after the last move.
        if (w.move.stage != STAGE_NONE || !w.buffered_actions.empty() ||
            IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT) ||
            IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) || GetMouseWheelMove() != 0 ||
            GetKeyPressed() || IsKeyDown(KEY_Z) || IsKeyDown(KEY_X) || IsWindowResized())
            active_until = GetTime() + .5;

        bool idle = GetTime() >= active_until;
        // The selection outline is the only animation that continues at rest.
        bool pulse = idle && IsWindowFocused() &&
            std::any_of(w.tiles.begin(), w.tiles.end(), [](const Tile &t) { return t.selected; });
        SetTargetFPS(pulse ? 20 : 144);
        if (idle && !pulse)
            EnableEventWaiting();
        else
            DisableEventWaiting();

        EndDrawing();

        if (WindowShouldClose())
            break;
    }
}
