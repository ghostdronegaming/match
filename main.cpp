#include "raylib.h"
#include <cstdlib>
#include <ctime>
#include <vector>
#include <algorithm>
#include <cmath>

// --------------------------------------------------
// Constants
// --------------------------------------------------
static const int TILE_SIZE = 42;
static const int ROWS = 8;
static const int COLS = 8;
static const int TILE_TYPES = 5;
static const float FALL_SPEED = 900.0f;

static const int BASE_POINTS = 10;

// --------------------------------------------------
// Tile
// --------------------------------------------------
struct Tile
{
    int type;       // -1 = empty
    float yOffset;  // falling animation
};

// --------------------------------------------------
// Floating score popup
// --------------------------------------------------
struct FloatingText
{
    Vector2 pos;
    int value;
    float life;     // seconds
};

// --------------------------------------------------
// Utility
// --------------------------------------------------
bool IsInsideGrid(int r, int c)
{
    return r >= 0 && r < ROWS && c >= 0 && c < COLS;
}

// --------------------------------------------------
// Match Detection
// --------------------------------------------------
bool HasMatchAt(Tile grid[ROWS][COLS], int row, int col)
{
    int type = grid[row][col].type;
    if (type < 0) return false;

    int count = 1;
    for (int c = col - 1; c >= 0 && grid[row][c].type == type; c--) count++;
    for (int c = col + 1; c < COLS && grid[row][c].type == type; c++) count++;
    if (count >= 3) return true;

    count = 1;
    for (int r = row - 1; r >= 0 && grid[r][col].type == type; r--) count++;
    for (int r = row + 1; r < ROWS && grid[r][col].type == type; r++) count++;
    return count >= 3;
}

// --------------------------------------------------
// Clear matches + count tiles
// --------------------------------------------------
int ClearAllMatches(Tile grid[ROWS][COLS], bool &bigMatch)
{
    bool marked[ROWS][COLS] = {};
    int cleared = 0;
    bigMatch = false;

    // Horizontal
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 2; c++)
        {
            int t = grid[r][c].type;
            if (t >= 0 &&
                t == grid[r][c + 1].type &&
                t == grid[r][c + 2].type)
            {
                int len = 0;
                for (int k = c; k < COLS && grid[r][k].type == t; k++)
                {
                    marked[r][k] = true;
                    len++;
                }
                if (len >= 4) bigMatch = true;
            }
        }

    // Vertical
    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS - 2; r++)
        {
            int t = grid[r][c].type;
            if (t >= 0 &&
                t == grid[r + 1][c].type &&
                t == grid[r + 2][c].type)
            {
                int len = 0;
                for (int k = r; k < ROWS && grid[k][c].type == t; k++)
                {
                    marked[k][c] = true;
                    len++;
                }
                if (len >= 4) bigMatch = true;
            }
        }

    // Apply clear
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (marked[r][c])
            {
                grid[r][c].type = -1;
                cleared++;
            }

    return cleared;
}

// --------------------------------------------------
// Grid Logic
// --------------------------------------------------
void FillGridNoMatches(Tile grid[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
        {
            do {
                grid[r][c].type = GetRandomValue(0, TILE_TYPES - 1);
            } while (HasMatchAt(grid, r, c));
            grid[r][c].yOffset = 0;
        }
}

void ApplyGravity(Tile grid[ROWS][COLS])
{
    for (int c = 0; c < COLS; c++)
    {
        int writeRow = ROWS - 1;
        for (int r = ROWS - 1; r >= 0; r--)
        {
            if (grid[r][c].type != -1)
            {
                if (writeRow != r)
                {
                    grid[writeRow][c].type = grid[r][c].type;
                    grid[writeRow][c].yOffset =
                        (r - writeRow) * TILE_SIZE;
                    grid[r][c].type = -1;
                }
                writeRow--;
            }
        }
    }
}

void RefillGrid(Tile grid[ROWS][COLS])
{
    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS; r++)
            if (grid[r][c].type == -1)
            {
                do {
                    grid[r][c].type = GetRandomValue(0, TILE_TYPES - 1);
                } while (HasMatchAt(grid, r, c));
                grid[r][c].yOffset = -(ROWS - r) * TILE_SIZE;
            }
}

void UpdateAnimations(Tile grid[ROWS][COLS], float dt)
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
        {
            if (grid[r][c].yOffset < 0)
            {
                grid[r][c].yOffset += FALL_SPEED * dt;
                if (grid[r][c].yOffset > 0)
                    grid[r][c].yOffset = 0;
            }
        }
}

bool IsBoardAnimating(Tile grid[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (grid[r][c].yOffset != 0)
                return true;
    return false;
}

// --------------------------------------------------
// Rendering
// --------------------------------------------------
Vector2 GetBoardOrigin()
{
    return {
        (GetScreenWidth() - COLS * TILE_SIZE) / 2.0f,
        (GetScreenHeight() - ROWS * TILE_SIZE) / 2.0f
    };
}

void DrawGrid(Tile grid[ROWS][COLS], Texture2D tiles[TILE_TYPES], Vector2 origin)
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
        {
            if (grid[r][c].type < 0) continue;
            DrawTexture(
                tiles[grid[r][c].type],
                origin.x + c * TILE_SIZE,
                origin.y + r * TILE_SIZE + grid[r][c].yOffset,
                WHITE);
        }
}

// --------------------------------------------------
// Floating text update & draw
// --------------------------------------------------
void UpdateFloatingTexts(std::vector<FloatingText> &texts, float dt)
{
    for (auto &t : texts)
    {
        t.life -= dt;
        t.pos.y -= 40 * dt;
    }

    texts.erase(
        std::remove_if(texts.begin(), texts.end(),
            [](const FloatingText &t) { return t.life <= 0; }),
        texts.end());
}

void DrawFloatingTexts(const std::vector<FloatingText> &texts)
{
    for (const auto &t : texts)
    {
        DrawText(
            TextFormat("+%d", t.value),
            t.pos.x, t.pos.y,
            20,
            YELLOW);
    }
}

// --------------------------------------------------
// Main
// --------------------------------------------------
int main()
{
    InitWindow(800, 500, "Match-3 Planets");
    InitAudioDevice();
    SetTargetFPS(60);
    std::srand(time(nullptr));

    // Background
    Texture2D background = LoadTexture("assets/match3background.jpg");

    // Tiles
    Texture2D tiles[TILE_TYPES] = {
        LoadTexture("assets/redplanet.png"),
        LoadTexture("assets/blueplanet.png"),
        LoadTexture("assets/pinkplanet.png"),
        LoadTexture("assets/brownplanet.png"),
        LoadTexture("assets/yellowplanet.png")
    };

    // Sounds (8 total)
    Sound sSelect      = LoadSound("sounds/tick.wav");
    Sound sSwap        = LoadSound("sounds/swap.wav");
    Sound sInvalid     = LoadSound("sounds/swaperror.wav");
    Sound sBigMatch    = LoadSound("sounds/bigmatch.wav");
    Sound sCombo       = LoadSound("sounds/additionalmatch.wav");
    Sound sMatch[3] = {
        LoadSound("sounds/match_a.wav"),
        LoadSound("sounds/match_b.wav"),
        LoadSound("sounds/match_c.wav")
    };

    Tile grid[ROWS][COLS];
    FillGridNoMatches(grid);

    int score = 0;
    int combo = 0;
    int selR = -1, selC = -1;
    std::vector<FloatingText> floatingTexts;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        UpdateAnimations(grid, dt);
        UpdateFloatingTexts(floatingTexts, dt);

        Vector2 origin = GetBoardOrigin();

        if (!IsBoardAnimating(grid) &&
            IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 m = GetMousePosition();
            int c = (m.x - origin.x) / TILE_SIZE;
            int r = (m.y - origin.y) / TILE_SIZE;

            if (IsInsideGrid(r, c))
            {
                if (selR == -1)
                {
                    selR = r; selC = c;
                    PlaySound(sSelect);
                }
                else
                {
                    if (abs(selR - r) + abs(selC - c) == 1)
                    {
                        std::swap(grid[selR][selC].type, grid[r][c].type);
                        PlaySound(sSwap);

                        bool bigMatch;
                        int clearedTotal = 0;

                        while (true)
                        {
                            int cleared = ClearAllMatches(grid, bigMatch);
                            if (cleared == 0) break;

                            combo++;
                            clearedTotal += cleared;

                            int multiplier = (combo == 1 ? 1 : combo == 2 ? (double)1.5 : 2);
                            int gained = cleared * BASE_POINTS * multiplier;
                            score += gained;

                            floatingTexts.push_back({
                                { origin.x + selC * TILE_SIZE,
                                  origin.y + selR * TILE_SIZE },
                                gained,
                                1.0f });

                            PlaySound(bigMatch ? sBigMatch : sMatch[GetRandomValue(0, 2)]);
                            ApplyGravity(grid);
                            RefillGrid(grid);
                        }

                        if (clearedTotal == 0)
                        {
                            std::swap(grid[selR][selC].type, grid[r][c].type);
                            PlaySound(sInvalid);
                        }
                        else if (combo > 1)
                        {
                            PlaySound(sCombo);
                        }

                        combo = 0;
                    }
                    selR = -1;
                }
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(background, 0, 0, WHITE);

        DrawRectangle(origin.x, origin.y,
                      COLS * TILE_SIZE, ROWS * TILE_SIZE,
                      Color{0, 0, 0, 160});

        DrawGrid(grid, tiles, origin);
        DrawFloatingTexts(floatingTexts);

        DrawText(TextFormat("Score: %d", score), 20, 20, 24, WHITE);

        EndDrawing();
    }

    // Cleanup
    UnloadTexture(background);
    for (auto &t : tiles) UnloadTexture(t);

    UnloadSound(sSelect);
    UnloadSound(sSwap);
    UnloadSound(sInvalid);
    UnloadSound(sBigMatch);
    UnloadSound(sCombo);
    for (auto &s : sMatch) UnloadSound(s);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}

