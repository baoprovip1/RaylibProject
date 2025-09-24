#include "raylib.h"

const int screenWidth = 800;
const int screenHeight = 450;

const int centerScreenX = screenWidth / 2;
const int centerScreenY = screenHeight / 2;

struct Ball{
    float x = centerScreenX;
    float y = centerScreenY;
    int radius = 10;
    float speedX = 300;
    float speedY = 300;
};

void shouldCloseWindow(bool &exit){
    if (IsKeyPressed(KEY_X)){
        exit = true;
    }
}

int main(void)
{
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(screenWidth, screenHeight, "Basic Program");

    Ball mainBall;

    bool exit = false;
    while (!exit && !WindowShouldClose())
    {
        shouldCloseWindow(exit);

        float delta = GetFrameTime(); // Thời gian giữa 2 frame

        // Cập nhật vị trí bóng theo frame
        mainBall.x += mainBall.speedX * delta;
        mainBall.y += mainBall.speedY * delta;

        // Bật lại khi chạm cạnh
        if ((mainBall.x <= mainBall.radius) || (mainBall.x >= screenWidth - mainBall.radius)) {
            mainBall.speedX *= -1;
            // Đảm bảo bóng không vượt ra ngoài
            if (mainBall.x < mainBall.radius) mainBall.x = mainBall.radius;
            if (mainBall.x > screenWidth - mainBall.radius) mainBall.x = screenWidth - mainBall.radius;
        }
        if ((mainBall.y <= mainBall.radius) || (mainBall.y >= screenHeight - mainBall.radius)) {
            mainBall.speedY *= -1;
            if (mainBall.y < mainBall.radius) mainBall.y = mainBall.radius;
            if (mainBall.y > screenHeight - mainBall.radius) mainBall.y = screenHeight - mainBall.radius;
        }
        
        // start draw window
        BeginDrawing();
            // background color
            ClearBackground(BLACK);
            DrawFPS(10,10);
            DrawCircle((int)mainBall.x, (int)mainBall.y, mainBall.radius, WHITE);
        
        EndDrawing();
    }

    CloseWindow();

    return 0;
}