#include "raylib.h"
#include "raymath.h"
#include <math.h>

int screenWidth = 800;
int screenHeight = 450;

struct Ball {
    float x;
    float y;
    int radius = 10;
    float speedX = 0;
    float speedY = 0;
};

void shouldCloseWindow(bool &exit) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        exit = true;
        TraceLog(LOG_INFO, "ESC pressed!");
    }
}

int main(void)
{
    // SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(screenWidth, screenHeight, "Kéo - Thả Bắn Bóng");

    Ball mainBall = { screenWidth / 2.0f, screenHeight / 2.0f };

    bool exit = false;
    bool dragging = false;
    bool isFullscreen = false;
    Vector2 dragStart = {0, 0};
    Vector2 dragEnd = {0, 0};

    while (!exit && !WindowShouldClose())
    {
        shouldCloseWindow(exit);

        // Toggle Fullscreen Windowed
        if (IsKeyPressed(KEY_F)) {
            isFullscreen = !isFullscreen;

            if (isFullscreen) {
                ClearWindowState(FLAG_WINDOW_RESIZABLE); // Optional
                SetWindowState(FLAG_WINDOW_UNDECORATED);
                SetWindowSize(GetMonitorWidth(0), GetMonitorHeight(0));
                SetWindowPosition(0, 0);
            } else {
                ClearWindowState(FLAG_WINDOW_UNDECORATED);
                SetWindowSize(800, 450);
                SetWindowPosition(100, 100);
            }

            screenWidth = GetScreenWidth();
            screenHeight = GetScreenHeight();

            //Ép Raylib lấy lại focus sau resize
            SetWindowFocused();
        }

        float delta = GetFrameTime();
        Vector2 mouse = GetMousePosition();

        // Bắt đầu kéo
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            dragging = true;
            dragStart = mouse;
        }

        if (dragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            dragEnd = mouse;
        }

        // Thả chuột để bắn bóng
        if (dragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            dragging = false;

            Vector2 force = Vector2Subtract(dragStart, dragEnd);
            float maxPull = 300.0f;
            float pullLength = Vector2Length(force);
            if (pullLength > maxPull) {
                force = Vector2Scale(Vector2Normalize(force), maxPull);
                pullLength = maxPull;
            }

            // Dùng lực theo bình phương độ dài kéo → càng kéo dài càng mạnh
            float scaledPower = (pullLength * pullLength) / (maxPull * maxPull); // 0 → 1
            float maxSpeed = 1500.0f;

            Vector2 velocity = Vector2Scale(Vector2Normalize(force), scaledPower * maxSpeed);
            mainBall.speedX = velocity.x;
            mainBall.speedY = velocity.y;
        }

        // Cập nhật vị trí bóng
        mainBall.x += mainBall.speedX * delta;
        mainBall.y += mainBall.speedY * delta;

        // Ma sát giảm tốc
        float frictionForce = 50.0f;
        float vxReduce = frictionForce * delta;
        float vyReduce = frictionForce * delta;

        if (mainBall.speedX > 0) mainBall.speedX = fmax(mainBall.speedX - vxReduce, 0);
        else if (mainBall.speedX < 0) mainBall.speedX = fmin(mainBall.speedX + vxReduce, 0);

        if (mainBall.speedY > 0) mainBall.speedY = fmax(mainBall.speedY - vyReduce, 0);
        else if (mainBall.speedY < 0) mainBall.speedY = fmin(mainBall.speedY + vyReduce, 0);

        if (fabs(mainBall.speedX) < 0.5f) mainBall.speedX = 0;
        if (fabs(mainBall.speedY) < 0.5f) mainBall.speedY = 0;

        // Bật lại + giảm tốc khi chạm cạnh
        if ((mainBall.x <= mainBall.radius) || (mainBall.x >= screenWidth - mainBall.radius)) {
            mainBall.speedX *= -0.7f;
            if (mainBall.x < mainBall.radius) mainBall.x = mainBall.radius;
            if (mainBall.x > screenWidth - mainBall.radius) mainBall.x = screenWidth - mainBall.radius;
        }

        if ((mainBall.y <= mainBall.radius) || (mainBall.y >= screenHeight - mainBall.radius)) {
            mainBall.speedY *= -0.7f;
            if (mainBall.y < mainBall.radius) mainBall.y = mainBall.radius;
            if (mainBall.y > screenHeight - mainBall.radius) mainBall.y = screenHeight - mainBall.radius;
        }

        // Vẽ khung
        BeginDrawing();
            ClearBackground(BLACK);
            DrawFPS(10, 10);
            DrawCircle((int)mainBall.x, (int)mainBall.y, mainBall.radius, WHITE);

            if (dragging) {
                DrawLineV(dragStart, dragEnd, RED);
                DrawCircleV(dragStart, 5, GREEN);
                DrawCircleV(dragEnd, 5, BLUE);
            }
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
