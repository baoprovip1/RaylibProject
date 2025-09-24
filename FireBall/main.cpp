#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <cstdlib>
#include <ctime>

int screenWidth = 800;
int screenHeight = 450;

// ---------------- Bullet ----------------
struct Bullet {
    Vector2 pos;
    Vector2 vel;
    float radius;
    bool active;
    float damage;

    Bullet(Vector2 p, Vector2 v, float dmg) {
        pos = p;
        vel = v;
        radius = 6;
        active = true;
        damage = dmg;
    }

    void Update(float dt) {
        if (active) {
            pos = Vector2Add(pos, Vector2Scale(vel, dt));
            if (pos.x < 0 || pos.x > screenWidth || pos.y < 0 || pos.y > screenHeight)
                active = false;
        }
    }

    void Draw() {
        if (active) DrawCircleV(pos, radius, RED);
    }
};

// ---------------- Enemy ----------------
struct Enemy {
    Vector2 pos;
    float size;
    int hp;
    int maxHp;
    int damage;
    bool alive;
    float speed;

    Enemy(Vector2 p, int health, int dmg) {
        pos = p;
        size = 16;
        hp = health;
        maxHp = health;
        damage = dmg;
        alive = true;
        speed = 60.0f;
    }

    void Update(float dt, Vector2 gunPos) {
        if (!alive) return;
        Vector2 dir = Vector2Subtract(gunPos, pos);
        if (Vector2Length(dir) > 1) {
            dir = Vector2Normalize(dir);
            pos = Vector2Add(pos, Vector2Scale(dir, speed * dt));
        }
    }

    void Draw() {
        if (!alive) return;
        DrawRectangle(pos.x - size/2, pos.y - size/2, size, size, RED);

        // thanh máu
        int barWidth = 20;
        int barHeight = 4;
        int x = pos.x - barWidth/2;
        int y = pos.y - size/2 - 8;
        DrawRectangle(x, y, barWidth, barHeight, DARKGRAY);
        int hpW = (int)((float)hp/maxHp * barWidth);
        if (hpW > 0) DrawRectangle(x, y, hpW, barHeight, GREEN);
    }
};

// ---------------- Gun ----------------
class Gun {
private:
    Vector2 pos;    
    float size;     
    Color color;    

    // shooting
    float fireTimer = 0.0f;     
    float fireCooldown = 0.25f; 
    float fireTimeAccum = 0.0f; 
    float bulletDamage = 3.0f;   
    bool overheated = false;
    float coolTimer = 0.0f;

    // dash + stamina
    float stamina = 100.0f;
    float staminaRegen = 20.0f;
    float dashCooldown = 0.3f;
    float dashCooldownTimer = 0.0f;
    bool dashing = false;
    Vector2 dashDir = {0, 0};
    float dashDistance = 80.0f;  
    float dashSpeed = 600.0f;    
    float dashProgress = 0.0f;   

public:
    std::vector<Bullet> bullets;
    int hp = 30;   
    int maxHp = 30;
    int healCount = 0;

    Gun(float px, float py, float psize, Color pcolor) {
        pos = {px, py};
        size = psize;
        color = pcolor;
    }

    void Update(float dt, Vector2 moveDir) {
        Vector2 mouse = GetMousePosition();
        Vector2 dir = Vector2Normalize(Vector2Subtract(mouse, pos));

        // Dash
        if (dashing) {
            float moveStep = dashSpeed * dt;
            pos = Vector2Add(pos, Vector2Scale(dashDir, moveStep));
            dashProgress += moveStep;
            if (dashProgress >= dashDistance) dashing = false;
        } else { 
            // Shooting
            if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                fireTimer -= dt;
                if (fireTimer <= 0.0f) {
                    Fire(dir);
                    fireTimer = fireCooldown;
                }
            }
        }

        // hệ thống nhiệt
        if (overheated) {
            coolTimer -= dt;
            if (coolTimer <= 0) {
                overheated = false;
                fireTimeAccum = 0;
            }
        } else {
            if (fireTimeAccum > 0) {
                fireTimeAccum -= dt * 1.0f;
                if (fireTimeAccum < 0) fireTimeAccum = 0;
            }
        }

        // stamina regen
        float regenRate = staminaRegen;
        bool moving = (fabs(moveDir.x) > 0.1f || fabs(moveDir.y) > 0.1f);
        if (moving) regenRate *= 0.9f;
        else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) regenRate *= 0.95f;
        stamina += regenRate * dt;
        if (stamina > 100.0f) stamina = 100.0f;

        // dash input
        if (IsKeyPressed(KEY_SPACE) && stamina >= 40.0f && dashCooldownTimer <= 0.0f && !dashing) {
            if (Vector2Length(moveDir) > 0.1f) {
                dashDir = Vector2Normalize(moveDir);
                dashing = true;
                dashProgress = 0.0f;
                stamina -= 40.0f;
                dashCooldownTimer = dashCooldown;

                fireTimer = fireCooldown;
                if (!overheated) {
                    fireTimeAccum -= 10.0f * 0.15f; 
                    if (fireTimeAccum < 0) fireTimeAccum = 0;
                }
            }
        }
        if (dashCooldownTimer > 0) dashCooldownTimer -= dt;

        for (auto &b : bullets) b.Update(dt);
    }

    void Fire(Vector2 dir) {
        if (dashing || overheated) return;
        Vector2 spawn = Vector2Add(pos, Vector2Scale(dir, size * 1.8f));
        Vector2 vel = Vector2Scale(dir, 400);
        bullets.push_back(Bullet(spawn, vel, bulletDamage));
        fireTimeAccum += 0.5f;
        if (fireTimeAccum >= 10.0f) {
            fireTimeAccum = 10.0f;
            overheated = true;
            coolTimer = 2.0f;
        }
    }

    void Draw() {
        float heatRatio = fireTimeAccum / 10.0f;
        if (heatRatio > 1) heatRatio = 1;
        Color barrelColor = ColorLerp(WHITE, RED, heatRatio);

        DrawCircleV(pos, size, WHITE); 
        Vector2 mouse = GetMousePosition();
        Vector2 dir = Vector2Subtract(mouse, pos);
        float angle = atan2f(dir.y, dir.x) * RAD2DEG;
        float barrelLength = size * 1.8f;
        float barrelWidth = size * 0.6f; 
        Rectangle barrel = {pos.x, pos.y, barrelLength, barrelWidth};
        Vector2 origin = {0, barrelWidth/2};
        DrawRectanglePro(barrel, origin, angle, barrelColor);

        for (auto &b : bullets) b.Draw();

        if (overheated) {
            DrawText("OVERHEATED!", pos.x - 60, pos.y - 60, 20, RED);
        }
    }

    void DrawBars() {
        int barWidth = 160;
        int barHeight = 18;
        int spacing = 20;  
        int totalBars = 3;
        int totalWidth = barWidth * totalBars + spacing * (totalBars - 1);

        int xStart = (screenWidth - totalWidth) / 2;
        int y = screenHeight - 40;

        // --- HP bar ---
        int x1 = xStart;
        DrawRectangleLines(x1, y, barWidth, barHeight, WHITE);
        DrawRectangle(x1, y, (int)(barWidth * ((float)hp / maxHp)), barHeight, RED);
        DrawText("HP", x1 + barWidth/2 - MeasureText("HP", 14)/2, y - 20, 14, LIGHTGRAY);

        // --- Stamina bar ---
        int x2 = x1 + barWidth + spacing;
        DrawRectangleLines(x2, y, barWidth, barHeight, WHITE);
        DrawRectangle(x2, y, (int)(barWidth * (stamina/100.0f)), barHeight, GREEN);
        DrawText("STAMINA", x2 + barWidth/2 - MeasureText("STAMINA", 14)/2, y - 20, 14, LIGHTGRAY);

        // --- Heat bar ---
        int x3 = x2 + barWidth + spacing;
        float ratio = fireTimeAccum / 10.0f;
        if (ratio > 1) ratio = 1;
        DrawRectangleLines(x3, y, barWidth, barHeight, WHITE);
        DrawRectangle(x3, y, (int)(barWidth * ratio), barHeight, overheated ? RED : ORANGE);
        DrawText("HEAT", x3 + barWidth/2 - MeasureText("HEAT", 14)/2, y - 20, 14, LIGHTGRAY);
    }


    void Move(float dx, float dy) {
        pos.x += dx;
        pos.y += dy;
        if (pos.x - size < 0) pos.x = size;
        if (pos.x + size > screenWidth) pos.x = screenWidth - size;
        if (pos.y - size < 0) pos.y = size;
        if (pos.y + size > screenHeight) pos.y = screenHeight - size;
    }

    Vector2 GetPos() { return pos; }
    float GetSize() { return size; }
    bool IsDashing() { return dashing; }

    void AddDamage(float val) { bulletDamage += val; }

    void Heal(int val) {
        if (healCount < 3) {
            hp += val;
            if (hp > maxHp) hp = maxHp;
            healCount++;
        }
    }

    void ResetWave() {
        hp = maxHp;
        healCount = 0;
    }
};

// ---------------- Spawn enemy ----------------
Vector2 RandomSpawnPos() {
    int edge = GetRandomValue(0, 3);
    switch (edge) {
        case 0: return {(float)GetRandomValue(0, screenWidth), 0};
        case 1: return {(float)screenWidth, (float)GetRandomValue(0, screenHeight)};
        case 2: return {(float)GetRandomValue(0, screenWidth), (float)screenHeight};
        default: return {0, (float)GetRandomValue(0, screenHeight)};
    }
}

// ---------------- Game State ----------------
enum GameState { MENU, PLAYING, LOSE };

// ---------------- MAIN ----------------
int main(void)
{
    InitWindow(screenWidth, screenHeight, "Wave Shooter");
    SetTargetFPS(60);
    srand(time(0));

    GameState state = MENU;
    Gun gun(200, 200, 20, WHITE);

    int wave = 1;
    int enemiesPerWave = 12;
    int enemyHp = 8;
    int enemyDmg = 2;

    std::vector<Enemy> enemies;
    int subwaveCount = 3;
    int currentSubwave = 0;
    int enemiesPerSubwave = enemiesPerWave / subwaveCount;

    auto SpawnSubwave = [&](){
        for (int i=0; i<enemiesPerSubwave; i++) {
            enemies.push_back(Enemy(RandomSpawnPos(), enemyHp, enemyDmg));
        }
    };

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        Vector2 moveDir = {0, 0};

        if (state == MENU) {
            BeginDrawing();
            ClearBackground(BLACK);
            DrawText("WAVE SHOOTER", screenWidth/2 - MeasureText("WAVE SHOOTER", 60)/2, 80, 60, YELLOW);

            Rectangle startBtn = {screenWidth/2 - 100, 250, 200, 60};
            DrawRectangleRounded(startBtn, 0.5, 20, DARKGRAY);
            DrawText("START", startBtn.x + startBtn.width/2 - MeasureText("START", 30)/2, startBtn.y + 15, 30, WHITE);

            if (CheckCollisionPointRec(GetMousePosition(), startBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                state = PLAYING;
                wave = 1;
                enemiesPerWave = 12;
                enemyHp = 8;
                enemyDmg = 2;
                subwaveCount = 3;
                enemiesPerSubwave = enemiesPerWave / subwaveCount;
                currentSubwave = 0;
                enemies.clear();
                gun = Gun(200, 200, 20, WHITE);
                gun.ResetWave();
                SpawnSubwave();
            }

            EndDrawing();
        }
        else if (state == PLAYING) {
            float speed = 200;
            if (IsKeyDown(KEY_D)) { gun.Move(speed * dt, 0); moveDir.x += 0.1; }
            if (IsKeyDown(KEY_A)) { gun.Move(-speed * dt, 0); moveDir.x -= 0.1; }
            if (IsKeyDown(KEY_S)) { gun.Move(0, speed * dt); moveDir.y += 0.1; }
            if (IsKeyDown(KEY_W)) { gun.Move(0, -speed * dt); moveDir.y -= 0.1; }

            gun.Update(dt, moveDir);

            // update enemies
            for (auto &e : enemies) e.Update(dt, gun.GetPos());

            // chống stack
            float minDist = 20.0f;
            for (size_t i = 0; i < enemies.size(); i++) {
                if (!enemies[i].alive) continue;
                for (size_t j = i + 1; j < enemies.size(); j++) {
                    if (!enemies[j].alive) continue;
                    float dist = Vector2Distance(enemies[i].pos, enemies[j].pos);
                    if (dist < minDist && dist > 0.01f) {
                        Vector2 dir = Vector2Normalize(Vector2Subtract(enemies[i].pos, enemies[j].pos));
                        float overlap = (minDist - dist) / 2.0f;
                        enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(dir, overlap));
                        enemies[j].pos = Vector2Subtract(enemies[j].pos, Vector2Scale(dir, overlap));
                    }
                }
            }

            // bullet-enemy
            for (auto &b : gun.bullets) {
                if (!b.active) continue;
                for (auto &e : enemies) {
                    if (!e.alive) continue;
                    if (CheckCollisionCircleRec(b.pos, b.radius,
                            {e.pos.x - e.size/2, e.pos.y - e.size/2, e.size, e.size})) {
                        e.hp -= (int)b.damage;
                        b.active = false;
                        if (e.hp <= 0) {
                            e.hp = 0;
                            e.alive = false;
                            gun.AddDamage(0.1f);
                            if (GetRandomValue(0,100) < 5) gun.Heal(5);
                        }
                        break;
                    }
                }
            }

            // enemy-gun collision
            Vector2 gp = gun.GetPos();
            for (auto &e : enemies) {
                if (!e.alive) continue;
                if (CheckCollisionCircles(gp, gun.GetSize(), e.pos, e.size/2)) {
                    if (!gun.IsDashing()) {
                        gun.hp -= e.damage;
                        e.alive = false;
                        if (gun.hp <= 0) {
                            state = LOSE;
                        }
                    }
                }
            }

            // spawn đợt tiếp (random khi còn 1-10 con)
            int aliveCount = 0;
            for (auto &e : enemies) if (e.alive) aliveCount++;
            if (aliveCount <= GetRandomValue(1, 10) && currentSubwave < subwaveCount-1) {
                currentSubwave++;
                SpawnSubwave();
            }

            // check wave end
            bool allDead = true;
            for (auto &e : enemies) if (e.alive) { allDead = false; break; }
            if (allDead && currentSubwave == subwaveCount-1) {
                wave++;
                enemiesPerWave += 8;
                enemyHp += 2;
                if (wave % 5 == 0) enemyDmg += 2;

                subwaveCount = 3;
                enemiesPerSubwave = enemiesPerWave / subwaveCount;
                currentSubwave = 0;
                enemies.clear();
                SpawnSubwave();
                gun.ResetWave();
            }

            BeginDrawing();
            ClearBackground(BLACK);
            DrawFPS(10, 10);

            DrawText(TextFormat("Wave: %d", wave), screenWidth/2 - 50, 20, 30, YELLOW);

            for (auto &e : enemies) e.Draw();

            gun.Draw();
            gun.DrawBars();

            EndDrawing();
        }
        else if (state == LOSE) {
            BeginDrawing();
            ClearBackground(BLACK);
            DrawText("YOU LOSE!", screenWidth/2 - MeasureText("YOU LOSE!", 60)/2, 80, 60, RED);

            Rectangle newGameBtn = {screenWidth/2 - 120, 200, 240, 60};
            Rectangle menuBtn = {screenWidth/2 - 120, 280, 240, 60};
            DrawRectangleRounded(newGameBtn, 0.5, 20, DARKGRAY);
            DrawRectangleRounded(menuBtn, 0.5, 20, DARKGRAY);
            DrawText("NEW GAME", newGameBtn.x + 40, newGameBtn.y + 15, 30, WHITE);
            DrawText("MAIN MENU", menuBtn.x + 40, menuBtn.y + 15, 30, WHITE);

            if (CheckCollisionPointRec(GetMousePosition(), newGameBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                state = PLAYING;
                wave = 1;
                enemiesPerWave = 12;
                enemyHp = 8;
                enemyDmg = 2;
                subwaveCount = 3;
                enemiesPerSubwave = enemiesPerWave / subwaveCount;
                currentSubwave = 0;
                enemies.clear();
                gun = Gun(200, 200, 20, WHITE);
                gun.ResetWave();
                SpawnSubwave();
            }

            if (CheckCollisionPointRec(GetMousePosition(), menuBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                state = MENU;
            }

            EndDrawing();
        }
    }

    CloseWindow();
    return 0;
}
