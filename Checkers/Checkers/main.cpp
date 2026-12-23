#include <raylib.h>
#include "gui/MainWindow.hpp"

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1240, 800, "Checkers");
    SetWindowMinSize(960, 640);
    SetTargetFPS(60);


    // Scoped so MainWindow & BoardWidget unload GPU textures/sounds BEFORE CloseWindow()
    {
        MainWindow window;
        while (!WindowShouldClose()) {
            window.update(GetFrameTime());
            BeginDrawing();
            window.draw();
            EndDrawing();
        }
    }
    
    CloseWindow();
    return 0;
}