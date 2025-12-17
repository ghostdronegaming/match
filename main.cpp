#include "raylib.h"
#include <cstdlib>
#include <ctime>
#include <cmath>

// --------------------------------------------------
// Constants
// --------------------------------------------------
static const int TILE_SIZE  = 42;
static const int ROWS       = 8;
static const int COLS       = 8;
static const int TILE_TYPES = 5;
static const float FALL_SPEED = 900.0f;

// --------------------------------------------------
// Tile Struct (logic + visual state)
// --------------------------------------------------
struct Tile
{
    int   type;      // -1 = empty
    float yOffset;   // animation offset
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

bool HasAnyMatch(Tile grid[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 2; c++)
        {
            int t = grid[r][c].type;
            if (t >= 0 &&
                t == grid[r][c + 1].type &&
                t == grid[r][c + 2].type)
                return true;
        }

    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS - 2; r++)
        {
            int t = grid[r][c].type;
            if (t >= 0 &&
                t == grid[r + 1][c].type &&
                t == grid[r + 2][c].type)
                return true;
        }

    return false;
}

bool ClearAllMatches(Tile grid[ROWS][COLS])
{
    bool marked[ROWS][COLS] = {};
    bool found = false;

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 2; c++)
        {
            int t = grid[r][c].type;
            if (t >= 0 &&
                t == grid[r][c + 1].type &&
                t == grid[r][c + 2].type)
            {
                for (int k = c; k < COLS && grid[r][k].type == t; k++)
                    marked[r][k] = true;
                found = true;
            }
        }

    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS - 2; r++)
        {
            int t = grid[r][c].type;
            if (t >= 0 &&
                t == grid[r + 1][c].type &&
                t == grid[r + 2][c].type)
            {
                for (int k = r; k < ROWS && grid[k][c].type == t; k++)
                    marked[k][c] = true;
                found = true;
            }
        }

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (marked[r][c])
                grid[r][c].type = -1;

    return found;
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
                }
                if (writeRow != r)
                    grid[r][c].type = -1;

                writeRow--;
            }
        }
    }
}

void RefillGridAnimated(Tile grid[ROWS][COLS])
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

bool IsBoardAnimating(Tile grid[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (grid[r][c].yOffset != 0)
                return true;
    return false;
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

// --------------------------------------------------
// Rendering
// --------------------------------------------------
Vector2 GetBoardOrigin()
{
    int w = COLS * TILE_SIZE;
    int h = ROWS * TILE_SIZE;

    return {
        (GetScreenWidth()  - w) / 2.0f,
        (GetScreenHeight() - h) / 2.0f
    };
}

void DrawGrid(Tile grid[ROWS][COLS], Texture2D tiles[TILE_TYPES], Vector2 origin)
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
        {
            if (grid[r][c].type < 0) continue;

            float x = origin.x + c * TILE_SIZE;
            float y = origin.y + r * TILE_SIZE + grid[r][c].yOffset;

            DrawTexture(tiles[grid[r][c].type], x, y, WHITE);
        }
}

// --------------------------------------------------
// Mouse Input
// --------------------------------------------------
bool GetTileUnderMouse(int &row, int &col, Vector2 origin)
{
    Vector2 m = GetMousePosition();
    col = (m.x - origin.x) / TILE_SIZE;
    row = (m.y - origin.y) / TILE_SIZE;
    return IsInsideGrid(row, col);
}

bool AreAdjacent(int r1, int c1, int r2, int c2)
{
    return abs(r1 - r2) + abs(c1 - c2) == 1;
}

// --------------------------------------------------
// Main
// --------------------------------------------------
int main()
{
    InitWindow(800, 500, "Match-3 Planets");
    SetTargetFPS(60);
    std::srand(time(nullptr));

    Texture2D background = LoadTexture("assets/match3background.jpg");

    Texture2D tiles[TILE_TYPES] = {
        LoadTexture("assets/redplanet.png"),
        LoadTexture("assets/blueplanet.png"),
        LoadTexture("assets/pinkplanet.png"),
        LoadTexture("assets/brownplanet.png"),
        LoadTexture("assets/yellowplanet.png")
    };

    Tile grid[ROWS][COLS];
    FillGridNoMatches(grid);

    int selectedRow = -1, selectedCol = -1;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        UpdateAnimations(grid, dt);

        Vector2 origin = GetBoardOrigin();

        if (!IsBoardAnimating(grid) &&
            IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            int r, c;
            if (GetTileUnderMouse(r, c, origin))
            {
                if (selectedRow == -1)
                {
                    selectedRow = r;
                    selectedCol = c;
                }
                else
                {
                    if (AreAdjacent(selectedRow, selectedCol, r, c))
                    {
                        std::swap(grid[selectedRow][selectedCol].type,
                                  grid[r][c].type);

                        if (!HasAnyMatch(grid))
                        {
                            std::swap(grid[selectedRow][selectedCol].type,
                                      grid[r][c].type);
                        }
                        else
                        {
                            while (ClearAllMatches(grid))
                            {
                                ApplyGravity(grid);
                                RefillGridAnimated(grid);
                            }
                        }
                    }
                    selectedRow = -1;
                }
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);
        // Background image
        DrawTexture(background, 0, 0, WHITE);
        // Grid background with opacity
        DrawRectangle(origin.x, origin.y, COLS * TILE_SIZE, ROWS * TILE_SIZE, Color{ 0, 0, 0, 200 });
        // Grid on top
        DrawGrid(grid, tiles, origin);

        if (selectedRow != -1)
        {
            DrawRectangleLines(
                origin.x + selectedCol * TILE_SIZE,
                origin.y + selectedRow * TILE_SIZE,
                TILE_SIZE, TILE_SIZE, RED);
        }

        EndDrawing();
    }

    UnloadTexture(background);
    for (auto &t : tiles) UnloadTexture(t);

    CloseWindow();
    return 0;
}

