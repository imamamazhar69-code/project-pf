// Name: Imama Mazhar (260201047) | Hania Khalid (260201077)
// Student ID: 260201047
// Section: B
// Course: Programming Fundamentals (CS07) - Fall 2026
// Instructor: Muhammad Usman Khan
// Project: Rush Hour Game (PART 1 of 4 - Dec 24)
//
// WHAT THIS PART INCLUDES:
//   1. Constants and simple structs
//   2. Dynamic 20x20 board using pointers (new / delete[])
//   3. Random board generator (35% buildings, 65% roads, all corners reachable)
//   4. Simple OpenGL drawing functions (rectangle, circle, line, car, text)
//   5. Displays the 20x20 board with the yellow taxi at the top-left corner (0, 0)

#include <GL/freeglut.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>

using namespace std;

// ==================== CONSTANTS ====================
const int WIN_WIDTH   = 980;
const int WIN_HEIGHT  = 760;

const int BOARD_SIZE  = 20;   // 20x20 grid
const int CELL_SIZE   = 35;   // each cell is 35x35 pixels
const int BOARD_X     = 20;   // left margin of the board
const int BOARD_Y     = 30;   // bottom margin of the board

const int TOTAL_CELLS     = 400; // 20 * 20
const int TOTAL_BUILDINGS = 140; // 35% of 400 = 140 buildings (65% = 260 roads)

const int ROAD     = 0;
const int BUILDING = 1;

// Direction numbers: 0 = UP, 1 = RIGHT, 2 = DOWN, 3 = LEFT
const int DR[4] = { -1, 0, 1, 0 };
const int DC[4] = { 0, 1, 0, -1 };

// ==================== SIMPLE STRUCTS ====================
struct Taxi {
    int row;
    int col;
    int colorType; // 0 = Yellow, 1 = Red
};

// Dynamic 20x20 board pointer (double pointer)
int** board = NULL;
Taxi taxi;

// ==================== BASIC HELPER FUNCTIONS ====================
// Returns a random integer from low to high (inclusive)
int getRandom(int low, int high) {
    if (high <= low) {
        return low;
    }
    return low + (rand() % (high - low + 1));
}

// Checks if (row, col) is inside the 20x20 grid
bool isInside(int row, int col) {
    if (row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE) {
        return true;
    }
    return false;
}

// Converts grid column to screen X pixel
float toPixelX(int col) {
    return BOARD_X + col * CELL_SIZE;
}

// Converts grid row to screen Y pixel (row 0 is at the top of the screen)
float toPixelY(int row) {
    return BOARD_Y + (BOARD_SIZE - 1 - row) * CELL_SIZE;
}

// ==================== DYNAMIC MEMORY (POINTERS) ====================
// Creates a 20x20 board on the heap using new
void createBoard() {
    board = new int*[BOARD_SIZE];
    for (int r = 0; r < BOARD_SIZE; r++) {
        board[r] = new int[BOARD_SIZE];
        for (int c = 0; c < BOARD_SIZE; c++) {
            board[r][c] = ROAD;
        }
    }
}

// Frees the 20x20 board memory using delete[]
void deleteBoard() {
    if (board == NULL) {
        return;
    }
    for (int r = 0; r < BOARD_SIZE; r++) {
        delete[] board[r];
    }
    delete[] board;
    board = NULL;
}

// ==================== BOARD GENERATION (35% / 65%) ====================
// Simple BFS check: returns true if all 4 corners and all road cells are reachable
bool allRoadsConnected(int** grid) {
    // All 4 corners must be roads
    if (grid[0][0] != ROAD || grid[0][19] != ROAD ||
        grid[19][0] != ROAD || grid[19][19] != ROAD) {
        return false;
    }

    bool visited[BOARD_SIZE][BOARD_SIZE];
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            visited[r][c] = false;
        }
    }

    int queueR[TOTAL_CELLS];
    int queueC[TOTAL_CELLS];
    int front = 0;
    int back = 0;

    queueR[back] = 0;
    queueC[back] = 0;
    back++;
    visited[0][0] = true;

    while (front < back) {
        int cr = queueR[front];
        int cc = queueC[front];
        front++;

        for (int d = 0; d < 4; d++) {
            int nr = cr + DR[d];
            int nc = cc + DC[d];
            if (isInside(nr, nc) && !visited[nr][nc] && grid[nr][nc] == ROAD) {
                visited[nr][nc] = true;
                queueR[back] = nr;
                queueC[back] = nc;
                back++;
            }
        }
    }

    // Count total road cells on the board
    int roadCount = 0;
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            if (grid[r][c] == ROAD) {
                roadCount++;
            }
        }
    }

    // Connected if visited roads == total roads
    if (back == roadCount) {
        return true;
    }
    return false;
}

// Places exactly 140 buildings (35%) and keeps 260 roads (65%) connected
void generateRandomBoard(int** grid) {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            grid[r][c] = ROAD;
        }
    }

    int placed = 0;
    int tries = 0;
    while (placed < TOTAL_BUILDINGS && tries < 5000) {
        tries++;
        int r = getRandom(0, BOARD_SIZE - 1);
        int c = getRandom(0, BOARD_SIZE - 1);

        // Keep taxi start cell and all 4 corners as roads
        if ((r == 0 && c == 0) || (r == 0 && c == 1) || (r == 1 && c == 0)) continue;
        if (r == 0 && c == 19) continue;
        if (r == 19 && c == 0) continue;
        if (r == 19 && c == 19) continue;

        if (grid[r][c] == ROAD) {
            grid[r][c] = BUILDING;
            if (allRoadsConnected(grid)) {
                placed++;
            } else {
                // Undo if placing this building traps any road
                grid[r][c] = ROAD;
            }
        }
    }
}

// ==================== SIMPLE DRAWING FUNCTIONS ====================
void drawRect(float x, float y, float w, float h, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
}

void drawRectBorder(float x, float y, float w, float h, float r, float g, float b) {
    glLineWidth(1.0f);
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
}

void drawCircle(float cx, float cy, float radius, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= 20; i++) {
            float angle = 2.0f * 3.14159f * i / 20.0f;
            glVertex2f(cx + radius * cos(angle), cy + radius * sin(angle));
        }
    glEnd();
}

void drawLine(float x1, float y1, float x2, float y2, float width,
              float r, float g, float b) {
    glLineWidth(width);
    glColor3f(r, g, b);
    glBegin(GL_LINES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
    glEnd();
}

void drawText(float x, float y, string text, void* font,
              float r, float g, float b) {
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (int i = 0; i < (int)text.length(); i++) {
        glutBitmapCharacter(font, text[i]);
    }
}

// Draws a car using a rectangle and two circles (wheels), as suggested in the spec
void drawCar(float x, float y, float r, float g, float b, bool isTaxi) {
    // Two wheels (circles)
    drawCircle(x + 9,  y + 9, 4.5f, 0.1f, 0.1f, 0.1f);
    drawCircle(x + 26, y + 9, 4.5f, 0.1f, 0.1f, 0.1f);

    // Main car body (rectangle)
    drawRect(x + 4, y + 10, 27, 12, r, g, b);
    drawRectBorder(x + 4, y + 10, 27, 12, 0.1f, 0.1f, 0.1f);

    // Roof / windshield
    drawRect(x + 9, y + 22, 17, 7, 0.75f, 0.90f, 1.0f);

    // Small sign on top for the player's taxi
    if (isTaxi) {
        drawRect(x + 13, y + 29, 9, 3, 0.1f, 0.1f, 0.1f);
    }
}

// Draws the 20x20 grid: WHITE roads and BLACK buildings
void drawBoard() {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            float x = toPixelX(c);
            float y = toPixelY(r);
            if (board[r][c] == BUILDING) {
                drawRect(x, y, CELL_SIZE, CELL_SIZE, 0.05f, 0.05f, 0.07f);
                drawRectBorder(x + 2, y + 2, CELL_SIZE - 4, CELL_SIZE - 4, 0.25f, 0.25f, 0.30f);
            } else {
                drawRect(x, y, CELL_SIZE, CELL_SIZE, 1.0f, 1.0f, 1.0f);
                drawRectBorder(x, y, CELL_SIZE, CELL_SIZE, 0.85f, 0.85f, 0.88f);
            }
        }
    }
}

// ==================== DISPLAY & CALLBACKS ====================
void display() {
    glClearColor(0.12f, 0.14f, 0.20f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    drawBoard();

    // Draw player taxi at its starting position (top-left corner)
    drawCar(toPixelX(taxi.col), toPixelY(taxi.row), 1.0f, 0.85f, 0.0f, true);

    // Simple side panel text
    drawText(745, 700, "RUSH HOUR", GLUT_BITMAP_TIMES_ROMAN_24, 1.0f, 0.85f, 0.2f);
    drawText(745, 650, "Part 1: Board Ready!", GLUT_BITMAP_HELVETICA_18, 0.9f, 0.95f, 1.0f);
    drawText(745, 610, "Press R: New Board", GLUT_BITMAP_HELVETICA_12, 0.8f, 0.85f, 0.9f);
    drawText(745, 585, "Press ESC: Exit", GLUT_BITMAP_HELVETICA_12, 0.8f, 0.85f, 0.9f);

    glutSwapBuffers();
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) { // ESC key
        deleteBoard();
        exit(0);
    }
    if (key == 'r' || key == 'R') {
        generateRandomBoard(board);
    }
    glutPostRedisplay();
}

void setupWindow() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WIN_WIDTH, 0, WIN_HEIGHT, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char* argv[]) {
    srand(time(0));

    createBoard();
    generateRandomBoard(board);

    // Start taxi at top-left corner (0, 0)
    taxi.row = 0;
    taxi.col = 0;
    taxi.colorType = 0;

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(WIN_WIDTH, WIN_HEIGHT);
    glutInitWindowPosition(100, 40);
    glutCreateWindow("Rush Hour - Part 1 (Board & Dynamic Memory)");
    setupWindow();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);

    glutMainLoop();
    deleteBoard();
    return 0;
}
