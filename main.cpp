#include "raylib.h"
#include <cstdlib>
#include <ctime>
#include <vector>

static const int TILE_SIZE = 42;
static const int ROWS = 8;
static const int COLS = 8;
static const int TILE_TYPES = 5;

Vector2 boardOrigin;

// --------------------------------------------------
// Utility
// --------------------------------------------------
bool IsInsideGrid(int row, int col)
{
    return row >= 0 && row < ROWS && col >= 0 && col < COLS;
}

// --------------------------------------------------
// Match Detection
// --------------------------------------------------
bool HasMatchAt(int grid[ROWS][COLS], int row, int col)
{
    int type = grid[row][col];
    int count;

    // Horizontal
    count = 1;
    for (int c = col - 1; c >= 0 && grid[row][c] == type; c--) count++;
    for (int c = col + 1; c < COLS && grid[row][c] == type; c++) count++;
    if (count >= 3) return true;

    // Vertical
    count = 1;
    for (int r = row - 1; r >= 0 && grid[r][col] == type; r--) count++;
    for (int r = row + 1; r < ROWS && grid[r][col] == type; r++) count++;
    if (count >= 3) return true;

    return false;
}

bool HasAnyMatch(int grid[ROWS][COLS])
{
    // Horizontal
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 2; c++)
        {
            int t = grid[r][c];
            if(t >= 0 &&
               t == grid[r][c + 1] &&
               t == grid[r][c + 2])
                return true;
        }

    // Vertical
    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS - 2; r++)
        {
            int t = grid[r][c];
            if (t >= 0 &&
                t == grid[r + 1][c] &&
                t == grid[r + 2][c])
                return true;
        }

    return false;
}

bool ClearAllMatches(int grid[ROWS][COLS])
{
    bool marked[ROWS][COLS] = {false};
    bool found = false;

    // Horizontal
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 2; c++)
        {
            int t = grid[r][c];
            if (t >= 0 &&
                t == grid[r][c + 1] &&
                t == grid[r][c + 2])
            {
                int k = c;
                while(k < COLS && grid[r][k] == t)
                {
                    marked[r][k] = true;
                    k++;
                }
                found = true;
            }
        }

    // Vertical
    for (int c = 0; c < COLS; c++)
        for (int r = 0; r < ROWS - 2; r++)
        {
            int t = grid[r][c];
            if (t >= 0 &&
                t == grid[r + 1][c] &&
                t == grid[r + 2][c])
            {
                int k = r;
                while (k < ROWS && grid[k][c] == t)
                {
                    marked[k][c] = true;
                    k++;
                }
                found = true;
            }
        }

    // Apply clearing
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (marked[r][c])
                grid[r][c] = -1;

    return found;
}

// --------------------------------------------------
// Grid Logic
// --------------------------------------------------
void FillGridNoMatches(int grid[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            do
            {
                grid[r][c] = GetRandomValue(0, TILE_TYPES - 1);
            }
            while (HasMatchAt(grid, r, c));
        }
    }
}

void RefillGrid(int grid[ROWS][COLS])
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            if (grid[r][c] == -1)
            {
                grid[r][c] = GetRandomValue(0, TILE_TYPES - 1);
            }
        }
    }
}

// --------------------------------------------------
// Rendering
// --------------------------------------------------
void DrawGrid(int grid[ROWS][COLS], Texture2D tiles[TILE_TYPES])
{
    int grid_width = ROWS * TILE_SIZE;
    int grid_height = COLS * TILE_SIZE;

    boardOrigin = (Vector2)
        {
            (GetScreenWidth() - grid_width) / 2.f,
            (GetScreenHeight() - grid_height) / 2.f
        };

    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            int type = grid[r][c];
            if (type < 0) continue;

            int x = boardOrigin.x + c * TILE_SIZE;
            int y = boardOrigin.y + r * TILE_SIZE;

            DrawTexture(tiles[type], x, y, WHITE);
        }
    }
}

// --------------------------------------------------
// Mouse Input
// --------------------------------------------------
bool GetTileUnderMouse(int &row, int &col)
{
    Vector2 mouse = GetMousePosition();

    col = (mouse.x - boardOrigin.x) / TILE_SIZE;
    row = (mouse.y - boardOrigin.y) / TILE_SIZE;

    return IsInsideGrid(row, col);
}

bool AreAdjacent(int r1, int c1, int r2, int c2)
{
    return (abs(r1 - r2) + abs(c1 - c2)) == 1;
}

// --------------------------------------------------
// Main
// --------------------------------------------------
int main()
{
    const int screen_width = 800;
    const int screen_height = 500;

    InitWindow(screen_width, screen_height, "Match 3 Planets");
    SetTargetFPS(60);
    std::srand((unsigned)time(nullptr));

    Texture2D tiles[TILE_TYPES];
    tiles[0] = LoadTexture("assets/redplanet.png");
    tiles[1] = LoadTexture("assets/blueplanet.png");
    tiles[2] = LoadTexture("assets/pinkplanet.png");
    tiles[3] = LoadTexture("assets/brownplanet.png");
    tiles[4] = LoadTexture("assets/yellowplanet.png");

    int grid[ROWS][COLS];
    FillGridNoMatches(grid);

    int selectedRow = -1, selectedCol = -1;

    while (!WindowShouldClose())
    {
        // Mouse input
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            int r, c;
            if (GetTileUnderMouse(r, c))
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
                        std::swap(grid[selectedRow][selectedCol], grid[r][c]);

                        if (!HasAnyMatch(grid))
                        {
                            // Invalid swap → revert
                            std::swap(grid[selectedRow][selectedCol], grid[r][c]);
                        }
                        else
                        {
                            // Resolve all cascades
                            while (ClearAllMatches(grid))
                            {
                                RefillGrid(grid);
                            }
                                    
                        }
                    }
                    selectedRow = -1;
                }
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);

        DrawGrid(grid, tiles);

        // Draw selection
        if (selectedRow != -1)
        {
            DrawRectangleLines(
                boardOrigin.x + selectedCol * TILE_SIZE,
                boardOrigin.y + selectedRow * TILE_SIZE,
                TILE_SIZE,
                TILE_SIZE,
                RED
            );
        }

        EndDrawing();
    }

    for (int i = 0; i < TILE_TYPES; i++)
        UnloadTexture(tiles[i]);

    CloseWindow();
    return 0;
}

