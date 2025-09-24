#include "raylib.h"
#include <string>
#include <vector>
#include <cmath>

const int screenWidth = 400;
const int screenHeight = 500;

struct Button {
    Rectangle bounds;
    const char* label;
};

std::vector<Button> CreateButtons(int startX, int startY, int btnWidth, int btnHeight, int spacing) {
    std::vector<const char*> labels = {
        "7","8","9","/",
        "4","5","6","*",
        "1","2","3","-",
        "C","0","=","+"
    };

    std::vector<Button> buttons;
    for (int i = 0; i < 16; ++i) {
        int row = i / 4;
        int col = i % 4;
        Rectangle rect = {
            (float)(startX + col * (btnWidth + spacing)),
            (float)(startY + row * (btnHeight + spacing)),
            (float)btnWidth,
            (float)btnHeight
        };
        buttons.push_back({ rect, labels[i] });
    }
    return buttons;
}

int main(void) {
    InitWindow(screenWidth, screenHeight, "Basic Calculator");
    SetTargetFPS(60);

    int btnWidth = 80;
    int btnHeight = 60;
    int startX = 20;
    int startY = 120;
    int spacing = 10;

    std::vector<Button> buttons = CreateButtons(startX, startY, btnWidth, btnHeight, spacing);

    std::string display = "";
    double firstNumber = 0;
    std::string currentOp = "";
    bool shouldClear = false;

    while (!WindowShouldClose()) {
        Vector2 mouse = GetMousePosition();

        // Kiểm tra click nút
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            for (Button &btn : buttons) {
                if (CheckCollisionPointRec(mouse, btn.bounds)) {
                    const char* key = btn.label;

                    if (key[0] >= '0' && key[0] <= '9') {
                        if (shouldClear) {
                            display = "";
                            shouldClear = false;
                        }
                        display += key;
                    }
                    else if (key[0] == 'C') {
                        display = "";
                        firstNumber = 0;
                        currentOp = "";
                    }
                    else if (key[0] == '=') {
                        if (!currentOp.empty() && !display.empty()) {
                            double secondNumber = std::stod(display);
                            if (currentOp == "+") firstNumber += secondNumber;
                            else if (currentOp == "-") firstNumber -= secondNumber;
                            else if (currentOp == "*") firstNumber *= secondNumber;
                            else if (currentOp == "/") firstNumber = (secondNumber != 0) ? firstNumber / secondNumber : 0;
                            display = std::to_string(firstNumber);
                            currentOp = "";
                            shouldClear = true;
                        }
                    }
                    else {
                        if (!display.empty()) {
                            firstNumber = std::stod(display);
                            currentOp = key;
                            shouldClear = true;
                        }
                    }
                }
            }
        }

        // Vẽ giao diện
        BeginDrawing();
        
            ClearBackground(BLACK);

            // Ô hiển thị
            DrawRectangle(10, 20, screenWidth - 20, 80, DARKGRAY);
            DrawRectangleLines(10, 20, screenWidth - 20, 80, WHITE);
            DrawText(display.c_str(), 20, 40, 30, WHITE);

            // Các nút
            for (Button &btn : buttons) {
                DrawRectangleRec(btn.bounds, GRAY);
                DrawRectangleLinesEx(btn.bounds, 2, WHITE);
                int textWidth = MeasureText(btn.label, 30);
                DrawText(btn.label,
                        btn.bounds.x + btn.bounds.width/2 - textWidth/2,
                        btn.bounds.y + btn.bounds.height/2 - 15,
                        30, BLACK);
            }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
