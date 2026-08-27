#include "raylib.h"
#include <vector>
#include <cstdlib>
#include <ctime>
#include <string>

// Şerit X koordinatları (Perspektif tabanlı merkezler)
const int LANES[3] = { 240, 300, 360 };

struct Player {
    int laneIndex; // 0: Sol, 1: Orta, 2: Sağ
    float y;
    float radius;
    bool isJumping;
    bool isDucking;
    float jumpVelocity;
    int duckTimer;
    Color color;
    std::string name;
};

struct Obstacle {
    float x, y;
    float width, height;
    int laneIndex;
    int type; // 0: Çıkılamayan Vagon, 1: Üzerine Çıkılabilen Vagon + Rampa, 2: Altından Geçilen Engel
    bool active;
};

struct Coin {
    float x, y;
    float radius;
    int laneIndex;
    bool active;
};

int main() {
    const int screenWidth = 600;
    const int screenHeight = 550;
    InitWindow(screenWidth, screenHeight, "Subway Runner - Tren Gari & Polis Takibi");
    SetTargetFPS(60);

    srand(time(0));

    // Oyun Durumu: 0 = Karakter Seçim, 1 = Oyun İçi, 2 = Game Over
    int gameState = 0;

    Player player = { 1, 460, 22.0f, false, false, 0.0f, 0, BLUE, "Mavi" };

    std::vector<Obstacle> obstacles;
    std::vector<Coin> coins;

    float spawnTimer = 0.0f;
    float coinSpawnTimer = 0.0f;
    int score = 0;
    int gold = 0;
    float gameSpeed = 3.5f;

    while (!WindowShouldClose()) {
        if (gameState == 0) {
            // --- KARAKTER SEÇİM EKRANI ---
            if (IsKeyPressed(KEY_ONE)) { player.color = BLUE; player.name = "Mavi"; gameState = 1; }
            if (IsKeyPressed(KEY_TWO)) { player.color = PINK; player.name = "Pembe"; gameState = 1; }
            if (IsKeyPressed(KEY_THREE)) { player.color = GREEN; player.name = "Uzayli"; gameState = 1; }
        }
        else if (gameState == 1) {
            // --- OYUN İÇİ MANTIK ---
            
            // Şerit Değiştirme
            if (IsKeyPressed(KEY_LEFT) && player.laneIndex > 0) player.laneIndex--;
            if (IsKeyPressed(KEY_RIGHT) && player.laneIndex < 2) player.laneIndex++;

            // Zıplama (Space veya Yukarı Ok)
            if ((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP)) && !player.isJumping && !player.isDucking) {
                player.isJumping = true;
                player.jumpVelocity = -10.0f;
            }

            // Eğilme (Aşağı Ok Tuşu)
            if (IsKeyPressed(KEY_DOWN) && !player.isJumping && !player.isDucking) {
                player.isDucking = true;
                player.duckTimer = 40;
            }

            if (player.isDucking) {
                player.duckTimer--;
                if (player.duckTimer <= 0) player.isDucking = false;
            }

            // Zıplama Fiziği
            if (player.isJumping) {
                player.y += player.jumpVelocity;
                player.jumpVelocity += 0.5f;
                if (player.y >= 460) {
                    player.y = 460;
                    player.isJumping = false;
                }
            }

            gameSpeed += 0.001f;

            // Engel Üretimi
            spawnTimer += GetFrameTime();
            if (spawnTimer > 1.5f) {
                spawnTimer = 0.0f;
                Obstacle obs;
                obs.laneIndex = rand() % 3;
                obs.x = LANES[obs.laneIndex];
                obs.y = 150;
                obs.width = 50;
                obs.height = 30;
                int r = rand() % 3;
                obs.type = r; // 0: Dev Vagon, 1: Rampalı Vagon, 2: Alçak Engel
                obs.active = true;
                obstacles.push_back(obs);
            }

            // Altın Üretimi
            coinSpawnTimer += GetFrameTime();
            if (coinSpawnTimer > 0.8f) {
                coinSpawnTimer = 0.0f;
                Coin c;
                c.laneIndex = rand() % 3;
                c.x = LANES[c.laneIndex];
                c.y = 150;
                c.radius = 8.0f;
                c.active = true;
                coins.push_back(c);
            }

            // Engelleri Güncelle & Çarpışma Testi
            for (auto& obs : obstacles) {
                obs.y += gameSpeed;

                if (obs.active && obs.laneIndex == player.laneIndex) {
                    if (obs.y >= 430 && obs.y <= 480) {
                        if (obs.type == 0) {
                            // Dev vagon - Çarpar
                            if (!player.isJumping || player.y > 420) gameState = 2;
                        } 
                        else if (obs.type == 1) {
                            // Rampalı vagon - Üzerine çıkılmalı
                            if (!player.isJumping) gameState = 2;
                        } 
                        else if (obs.type == 2) {
                            // Alçak engel - Eğilinmeli
                            if (!player.isDucking) gameState = 2;
                        }
                    }
                }
            }

            // Altınları Güncelle & Toplama Testi
            for (auto& c : coins) {
                c.y += gameSpeed;
                if (c.active && c.laneIndex == player.laneIndex) {
                    if (c.y >= 430 && c.y <= 480) {
                        c.active = false;
                        gold += 5;
                        score += 50;
                    }
                }
            }

            // Temizlik
            for (auto it = obstacles.begin(); it != obstacles.end();) {
                if (it->y > 520) { it = obstacles.erase(it); score += 10; } else { ++it; }
            }
            for (auto it = coins.begin(); it != coins.end();) {
                if (it->y > 520 || !it->active) { it = coins.erase(it); } else { ++it; }
            }
        }
        else if (gameState == 2) {
            // Yeniden Başlatma
            if (IsKeyPressed(KEY_ENTER)) {
                gameState = 0;
                obstacles.clear();
                coins.clear();
                player.laneIndex = 1;
                player.y = 460;
                score = 0;
                gold = 0;
                gameSpeed = 3.5f;
            }
        }

        // --- ÇİZİM (DRAW) ---
        BeginDrawing();
        ClearBackground(GetColor(0x0f172aff));

        if (gameState == 0) {
            // Karakter Seçim Ekranı
            DrawText("TREN GARI - KARAKTERINI SEC", screenWidth / 2 - 170, 120, 20, WHITE);
            DrawText("[1] Mavi Karakter", screenWidth / 2 - 80, 220, 18, BLUE);
            DrawText("[2] Pembe Karakter", screenWidth / 2 - 80, 270, 18, PINK);
            DrawText("[3] Uzayli Karakter", screenWidth / 2 - 80, 320, 18, GREEN);
            DrawText("Secmek istedigin tusuna bas", screenWidth / 2 - 110, 420, 16, LIGHTGRAY);
        }
        else {
            // Oyun Sahnesi / Tren Garı Rayları
            DrawRectangle(150, 150, 300, 370, GetColor(0x1e293bff));
            DrawLine(230, 150, 190, 520, GRAY);
            DrawLine(370, 150, 410, 520, GRAY);

            // Altınları Çiz
            for (const auto& c : coins) {
                if (c.active) DrawCircle(c.x, c.y, c.radius, GOLD);
            }

            // Engelleri Çiz
            for (const auto& obs : obstacles) {
                Color col = (obs.type == 0) ? RED : ((obs.type == 1) ? BLUE : DARKGREEN);
                DrawRectangle(obs.x - obs.width / 2, obs.y, obs.width, obs.height, col);
            }

            // Oyuncuyu Çiz
            float pY = player.y + (player.isDucking ? 10 : 0);
            float pRad = player.isDucking ? 14 : player.radius;
            DrawCircle(LANES[player.laneIndex], pY, pRad, player.color);

            // Polis Memuru (Arkamızda)
            DrawCircle(LANES[player.laneIndex], pY + 35, 20, DARKBLUE);
            DrawText("POLIS", LANES[player.laneIndex] - 18, pY + 28, 10, WHITE);

            // HUD Bilgileri
            DrawText(TextFormat("Puan: %d", score), 20, 20, 18, YELLOW);
            DrawText(TextFormat("Altin: %d", gold), 20, 45, 18, GOLD);
            DrawText("[Aşağı Ok]: Eğil | [Boşluk]: Zıpla", 20, 520, 14, LIGHTGRAY);

            if (gameState == 2) {
                DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.85f));
                DrawText("POLİS YAKALADI!", screenWidth / 2 - 110, screenHeight / 2 - 40, 28, RED);
                DrawText(TextFormat("Toplanan Altin: %d", gold), screenWidth / 2 - 80, screenHeight / 2, 18, GOLD);
                DrawText("Yeniden baslamak icin [ENTER] tusuna bas", screenWidth / 2 - 150, screenHeight / 2 + 45, 16, WHITE);
            }
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}