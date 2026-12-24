// Names: Imama Mazhar, Hania Khalid
// Roll Numbers: 260201047, 260201077
// Section: B
// Course: Programming Fundamentals (CS07) - Fall 2026
// Rush Hour Game - Day 1 (Board & Dynamic Memory)

#include "util.h"
#include <iostream>
#include <string>
#include <cstdlib>

using namespace std;

const int BOARD_SIZE = 20;
const int CELL_SIZE = 38;
const int BOARD_X = 20;
const int BOARD_Y = 40;
const int ROAD = 0;
const int BUILDING = 1;

int** board = NULL;
int taxiRow = 0;
int taxiCol = 0;
int score = 0;

int toPixelX(int col) {
    return BOARD_X + col * CELL_SIZE;
}

int toPixelY(int row) {
    return BOARD_Y + (BOARD_SIZE - 1 - row) * CELL_SIZE;
}

void createBoard() {
    board = new int*[BOARD_SIZE];
    for (int r = 0; r < BOARD_SIZE; r++) {
        board[r] = new int[BOARD_SIZE];
        for (int c = 0; c < BOARD_SIZE; c++) {
            board[r][c] = ROAD;
        }
    }
}

void freeBoard() {
    if (board == NULL) return;
    for (int r = 0; r < BOARD_SIZE; r++) {
        delete[] board[r];
    }
    delete[] board;
    board = NULL;
}

void buildCityLayout(int** grid) {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            grid[r][c] = ROAD;
        }
    }
    int count = 0;
    for (int r = 1; r < BOARD_SIZE - 1 && count < 140; r++) {
        for (int c = 1; c < BOARD_SIZE - 1 && count < 140; c++) {
            if (r % 3 != 0 && c % 4 != 0 && (r + c) % 5 != 0) {
                grid[r][c] = BUILDING;
                count++;
            }
        }
    }
}

void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void drawCar(int col, int row, float* color, bool isTaxi) {
    int x = toPixelX(col);
    int y = toPixelY(row);
    DrawCircle(x + 10, y + 9, 5, colors[BLACK]);
    DrawCircle(x + 28, y + 9, 5, colors[BLACK]);
    DrawRectangle(x + 4, y + 10, 30, 14, color);
    DrawRectangle(x + 10, y + 24, 18, 7, colors[SKY_BLUE]);
    if (isTaxi) DrawRectangle(x + 15, y + 31, 8, 3, colors[BLACK]);
}

void drawBoard() {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int x = toPixelX(c);
            int y = toPixelY(r);
            if (board[r][c] == BUILDING) {
                DrawSquare(x, y, CELL_SIZE, colors[BLACK]);
            } else {
                DrawSquare(x, y, CELL_SIZE, colors[WHITE]);
                DrawLine(x, y, x + CELL_SIZE, y, 1, colors[LIGHT_GRAY]);
                DrawLine(x, y, x, y + CELL_SIZE, 1, colors[LIGHT_GRAY]);
            }
        }
    }
}

void GameDisplay() {
    glClearColor(0.10f, 0.13f, 0.20f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    drawBoard();
    drawCar(taxiCol, taxiRow, colors[YELLOW], true);
    DrawString(800, 760, "RUSH HOUR", colors[GOLD]);
    DrawString(800, 700, "Score: " + Num2Str(score), colors[LIME_GREEN]);
    glutSwapBuffers();
}

void NonPrintableKeys(int key, int x, int y) {
    (void)key; (void)x; (void)y;
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y) {
    (void)x; (void)y;
    if (key == KEY_ESC) { freeBoard(); exit(0); }
    glutPostRedisplay();
}

void Timer(int unused) {
    (void)unused;
    glutTimerFunc(100, Timer, 0);
    glutPostRedisplay();
}

void MouseMoved(int x, int y) { (void)x; (void)y; }
void MousePressedAndMoved(int x, int y) { (void)x; (void)y; }
void MouseClicked(int button, int state, int x, int y) { (void)button; (void)state; (void)x; (void)y; }

int main(int argc, char* argv[]) {
    int windowWidth = 1020, windowHeight = 840;
    InitRandomizer();
    createBoard();
    buildCityLayout(board);
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("Rush Hour - Department of Computing");
    SetCanvasSize(windowWidth, windowHeight);
    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutPassiveMotionFunc(MouseMoved);
    glutMotionFunc(MousePressedAndMoved);
    glutTimerFunc(100, Timer, 0);
    glutMainLoop();
    freeBoard();
    return 0;
}
