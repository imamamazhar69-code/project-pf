// Names: Imama Mazhar, Hania Khalid
// Roll Numbers: 260201047, 260201077
// Section: B
// Course: Programming Fundamentals (CS07) - Fall 2026
// Project: Rush Hour Game (built on starter game.cpp + util.h)

#include "util.h"
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>

using namespace std;

const int BOARD_SIZE = 20, CELL_SIZE = 38, BOARD_X = 20, BOARD_Y = 40;
const int ROAD = 0, BUILDING = 1, TREE = 0, BOX = 1;
const int YELLOW_TAXI = 0, RED_TAXI = 1;
const int MAX_HS = 5, NUM_OBS = 10, MAX_PASS = 5, START_CARS = 4, MAX_CARS = 12;
const int TICK_MS = 25, GAME_MS = 180000, WIN_SCORE = 100;
const int YELLOW_DELAY = 120, RED_DELAY = 200;
const int MENU = 0, BOARD_HS = 1, TAXI_SEL = 2, NAME_IN = 3, PLAY = 4, OVER = 5;
const int DR[4] = { -1, 0, 1, 0 }, DC[4] = { 0, 1, 0, -1 };
const int CAR_COLORS[5] = { BLUE, TEAL, GREEN, PURPLE, CYAN };

struct Entity { int row, col, type, cooldown, overtakeCD, dir, color; bool active; };
struct Taxi { int row, col, colorType, carried, destR, destC, cooldown; bool hasPass; };

int screen = MENU, score = 0, drops = 0, overtakes = 0, timeLeft = GAME_MS;
int carCount = START_CARS, carTimer = 0, carDelay = 520, msgTimer = 0, hsCount = 0;
bool paused = false, madeTop5 = false;
string playerName = "", statusMsg = "", hsNames[MAX_HS];
int hsScores[MAX_HS];

int** board = NULL;
Entity* obs = NULL;
Entity* pass = NULL;
Entity* cars = NULL;
Taxi taxi;

bool inside(int r, int c) { return r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE; }
int px(int c) { return BOARD_X + c * CELL_SIZE; }
int py(int r) { return BOARD_Y + (BOARD_SIZE - 1 - r) * CELL_SIZE; }
void msg(string s) { statusMsg = s; msgTimer = 1800; }

string timeText(int ms) {
    int sec = (ms > 0) ? (ms + 999) / 1000 : 0;
    return Num2Str(sec / 60) + (sec % 60 < 10 ? ":0" : ":") + Num2Str(sec % 60);
}

void createMemory() {
    board = new int*[BOARD_SIZE];
    for (int r = 0; r < BOARD_SIZE; r++) board[r] = new int[BOARD_SIZE];
    obs = new Entity[NUM_OBS];
    pass = new Entity[MAX_PASS];
    cars = new Entity[START_CARS];
}

void freeMemory() {
    if (board != NULL) {
        for (int r = 0; r < BOARD_SIZE; r++) delete[] board[r];
        delete[] board;
        board = NULL;
    }
    delete[] obs;  obs = NULL;
    delete[] pass; pass = NULL;
    delete[] cars; cars = NULL;
}

void sortScores(string names[], int scores[], int n) {
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - 1 - i; j++)
            if (scores[j] < scores[j + 1]) {
                int tmpS = scores[j]; scores[j] = scores[j + 1]; scores[j + 1] = tmpS;
                string tmpN = names[j]; names[j] = names[j + 1]; names[j + 1] = tmpN;
            }
}

void loadScores(string names[], int scores[], int* count) {
    *count = 0;
    ifstream in("highscores.txt");
    if (!in.is_open()) return;
    while (*count < MAX_HS && in >> names[*count] >> scores[*count]) (*count)++;
    in.close();
    sortScores(names, scores, *count);
}

void saveScores(string names[], int scores[], int count) {
    ofstream out("highscores.txt");
    if (!out.is_open()) return;
    for (int i = 0; i < count; i++) out << names[i] << " " << scores[i] << endl;
    out.close();
}

void updateHighScores(string name, int sc) {
    madeTop5 = false;
    if (name == "") name = "Player";
    if (hsCount < MAX_HS) {
        hsNames[hsCount] = name; hsScores[hsCount] = sc; hsCount++; madeTop5 = true;
    } else if (sc > hsScores[MAX_HS - 1]) {
        hsNames[MAX_HS - 1] = name; hsScores[MAX_HS - 1] = sc; madeTop5 = true;
    }
    if (madeTop5) {
        sortScores(hsNames, hsScores, hsCount);
        saveScores(hsNames, hsScores, hsCount);
    }
}

int findAt(Entity* arr, int n, int r, int c, int skip = -1) {
    for (int i = 0; i < n; i++)
        if (i != skip && arr[i].active && arr[i].row == r && arr[i].col == c) return i;
    return -1;
}

bool allConnected(int** g) {
    if (g[0][0] != ROAD || g[0][19] != ROAD || g[19][0] != ROAD || g[19][19] != ROAD) return false;
    bool vis[BOARD_SIZE][BOARD_SIZE] = {};
    int qr[400], qc[400], f = 0, b = 0, roads = 0;
    qr[b] = 0; qc[b] = 0; b++; vis[0][0] = true;
    while (f < b) {
        int cr = qr[f], cc = qc[f]; f++;
        for (int d = 0; d < 4; d++) {
            int nr = cr + DR[d], nc = cc + DC[d];
            if (inside(nr, nc) && !vis[nr][nc] && g[nr][nc] == ROAD) {
                vis[nr][nc] = true; qr[b] = nr; qc[b] = nc; b++;
            }
        }
    }
    for (int r = 0; r < BOARD_SIZE; r++)
        for (int c = 0; c < BOARD_SIZE; c++)
            if (g[r][c] == ROAD) roads++;
    return b == roads;
}

void generateBoard(int** g) {
    for (int r = 0; r < BOARD_SIZE; r++)
        for (int c = 0; c < BOARD_SIZE; c++) g[r][c] = ROAD;
    int placed = 0, tries = 0;
    while (placed < 140 && tries < 5000) {
        tries++;
        int r = GetRandInRange(0, BOARD_SIZE), c = GetRandInRange(0, BOARD_SIZE);
        if ((r == 0 && c <= 1) || (r == 1 && c == 0)) continue;
        if ((r == 0 && c == 19) || (r == 19 && c == 0) || (r == 19 && c == 19)) continue;
        if (g[r][c] == ROAD) {
            g[r][c] = BUILDING;
            if (allConnected(g)) placed++;
            else g[r][c] = ROAD;
        }
    }
}

bool cellFree(int r, int c) {
    if (!inside(r, c) || board[r][c] == BUILDING) return false;
    if (r == taxi.row && c == taxi.col) return false;
    return findAt(obs, NUM_OBS, r, c) == -1 && findAt(pass, MAX_PASS, r, c) == -1 &&
           findAt(cars, carCount, r, c) == -1;
}

void spawnPass(int i) {
    int r, c;
    do { r = GetRandInRange(0, BOARD_SIZE); c = GetRandInRange(0, BOARD_SIZE); } while (!cellFree(r, c));
    pass[i] = { r, c, 0, 0, 0, 0, 0, true };
}

void addCar() {
    if (carCount >= MAX_CARS) return;
    Entity* bigger = new Entity[carCount + 1];
    for (int i = 0; i < carCount; i++) bigger[i] = cars[i];
    delete[] cars;
    cars = bigger;
    int r, c;
    do { r = GetRandInRange(0, BOARD_SIZE); c = GetRandInRange(0, BOARD_SIZE); }
    while (!cellFree(r, c) || abs(r - taxi.row) + abs(c - taxi.col) <= 2);
    cars[carCount] = { r, c, 0, 0, 0, (int)GetRandInRange(0, 4), CAR_COLORS[carCount % 5], true };
    carCount++;
}

void startGame() {
    delete[] cars;
    carCount = START_CARS;
    cars = new Entity[carCount];
    generateBoard(board);
    taxi = { 0, 0, taxi.colorType, -1, -1, -1, 0, false };
    score = 0; drops = 0; overtakes = 0; timeLeft = GAME_MS;
    carTimer = 0; carDelay = 520; paused = false; madeTop5 = false;

    for (int i = 0; i < NUM_OBS; i++) obs[i].active = false;
    for (int i = 0; i < MAX_PASS; i++) pass[i].active = false;
    for (int i = 0; i < carCount; i++) cars[i].active = false;

    for (int i = 0; i < NUM_OBS; i++) {
        int r, c;
        do { r = GetRandInRange(0, BOARD_SIZE); c = GetRandInRange(0, BOARD_SIZE); }
        while (!cellFree(r, c) || r + c <= 2);
        obs[i] = { r, c, (i % 2 == 0) ? TREE : BOX, 0, 0, 0, 0, true };
    }
    for (int i = 0; i < carCount; i++) {
        int r, c;
        do { r = GetRandInRange(0, BOARD_SIZE); c = GetRandInRange(0, BOARD_SIZE); }
        while (!cellFree(r, c) || r + c <= 2);
        cars[i] = { r, c, 0, 0, 0, (int)GetRandInRange(0, 4), CAR_COLORS[i % 5], true };
    }
    for (int i = 0; i < 4; i++) spawnPass(i);
    msg("Pick passenger!");
    screen = PLAY;
}

void changeScore(int* s, int delta, string text) { *s += delta; msg(text); }

void spaceAction() {
    if (!taxi.hasPass) {
        for (int i = 0; i < MAX_PASS; i++) {
            if (pass[i].active && abs(taxi.row - pass[i].row) + abs(taxi.col - pass[i].col) <= 1) {
                taxi.hasPass = true; taxi.carried = i; pass[i].active = false;
                do { taxi.destR = GetRandInRange(0, BOARD_SIZE); taxi.destC = GetRandInRange(0, BOARD_SIZE); }
                while (board[taxi.destR][taxi.destC] == BUILDING || findAt(obs, NUM_OBS, taxi.destR, taxi.destC) != -1 ||
                       (taxi.destR == pass[i].row && taxi.destC == pass[i].col));
                msg("Go to GREEN!");
                return;
            }
        }
        msg("Get closer!");
    } else if (taxi.row == taxi.destR && taxi.col == taxi.destC) {
        int slot = taxi.carried;
        taxi.hasPass = false; taxi.carried = -1;
        drops++; changeScore(&score, 10, "+10 Dropped!");
        spawnPass(slot);
        if (drops % 2 == 0) {
            addCar();
            carDelay = (carDelay - 50 < 180) ? 180 : carDelay - 50;
            msg("+1 Car & Faster!");
        }
    } else {
        msg("GREEN cell only!");
    }
}

void moveTaxi(int dir) {
    if (taxi.cooldown > 0) return;
    int delay = (taxi.colorType == YELLOW_TAXI) ? YELLOW_DELAY : RED_DELAY;
    int nr = taxi.row + DR[dir], nc = taxi.col + DC[dir];
    if (!inside(nr, nc) || board[nr][nc] == BUILDING) return;

    int oi = findAt(obs, NUM_OBS, nr, nc);
    if (oi != -1) {
        if (obs[oi].cooldown <= 0) {
            int p = (taxi.colorType == RED_TAXI) ? 2 : 4;
            changeScore(&score, -p, "-" + Num2Str(p) + " Obstacle!");
            obs[oi].cooldown = 700;
        }
        taxi.cooldown = delay; return;
    }
    int pi = findAt(pass, MAX_PASS, nr, nc);
    if (pi != -1) {
        if (pass[pi].cooldown <= 0) { changeScore(&score, -5, "-5 Person!"); pass[pi].cooldown = 900; }
        taxi.cooldown = delay; return;
    }
    int ci = findAt(cars, carCount, nr, nc);
    if (ci != -1) {
        if (cars[ci].cooldown <= 0) {
            int p = (taxi.colorType == RED_TAXI) ? 3 : 2;
            changeScore(&score, -p, "-" + Num2Str(p) + " Car!");
            cars[ci].cooldown = 900;
        }
        taxi.cooldown = delay; return;
    }

    int oldR = taxi.row, oldC = taxi.col;
    taxi.row = nr; taxi.col = nc; taxi.cooldown = delay;
    for (int i = 0; i < carCount; i++) {
        if (cars[i].overtakeCD > 0) continue;
        bool h = (nc != oldC && oldC == cars[i].col && abs(nr - cars[i].row) == 1);
        bool v = (nr != oldR && oldR == cars[i].row && abs(nc - cars[i].col) == 1);
        if (h || v) { overtakes++; changeScore(&score, 1, "+1 Overtake!"); cars[i].overtakeCD = 3000; }
    }
}

void moveTraffic() {
    for (int i = 0; i < carCount; i++) {
        int valid[4], vc = 0; bool fwdOk = false;
        for (int d = 0; d < 4; d++) {
            int nr = cars[i].row + DR[d], nc = cars[i].col + DC[d];
            if (!inside(nr, nc) || board[nr][nc] == BUILDING) continue;
            if (findAt(obs, NUM_OBS, nr, nc) != -1 || findAt(cars, carCount, nr, nc, i) != -1) continue;
            if (findAt(pass, MAX_PASS, nr, nc) != -1) continue;
            valid[vc++] = d;
            if (d == cars[i].dir) fwdOk = true;
        }
        if (vc == 0) continue;
        int d = (fwdOk && GetRandInRange(0, 3) != 0) ? cars[i].dir : valid[GetRandInRange(0, vc)];
        int nr = cars[i].row + DR[d], nc = cars[i].col + DC[d];
        cars[i].dir = d;
        if (nr == taxi.row && nc == taxi.col) {
            if (cars[i].cooldown <= 0) {
                int p = (taxi.colorType == RED_TAXI) ? 3 : 2;
                changeScore(&score, -p, "-" + Num2Str(p) + " Hit!");
                cars[i].cooldown = 900;
            }
            continue;
        }
        cars[i].row = nr; cars[i].col = nc;
    }
}

void SetCanvasSize(int w, int h) {
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}

void drawCar(int col, int row, float* clr, bool isTaxi) {
    int x = px(col), y = py(row);
    DrawCircle(x + 10, y + 9, 5, colors[BLACK]);
    DrawCircle(x + 28, y + 9, 5, colors[BLACK]);
    DrawRectangle(x + 4, y + 10, 30, 14, clr);
    DrawRectangle(x + 10, y + 24, 18, 7, colors[SKY_BLUE]);
    if (isTaxi) DrawRectangle(x + 15, y + 31, 8, 3, colors[BLACK]);
}

void drawBoardAndObjects() {
    for (int r = 0; r < BOARD_SIZE; r++)
        for (int c = 0; c < BOARD_SIZE; c++) {
            int x = px(c), y = py(r);
            if (board[r][c] == BUILDING) DrawSquare(x, y, CELL_SIZE, colors[BLACK]);
            else {
                DrawSquare(x, y, CELL_SIZE, colors[WHITE]);
                DrawLine(x, y, x + CELL_SIZE, y, 1, colors[LIGHT_GRAY]);
                DrawLine(x, y, x, y + CELL_SIZE, 1, colors[LIGHT_GRAY]);
            }
        }
    if (taxi.hasPass) DrawSquare(px(taxi.destC), py(taxi.destR), CELL_SIZE, colors[GREEN]);
    for (int i = 0; i < NUM_OBS; i++) {
        int x = px(obs[i].col), y = py(obs[i].row);
        if (obs[i].type == TREE) {
            DrawRectangle(x + 16, y + 4, 6, 14, colors[SADDLE_BROWN]);
            DrawCircle(x + 19, y + 24, 11, colors[FOREST_GREEN]);
        } else {
            DrawSquare(x + 7, y + 7, 24, colors[PERU]);
            DrawLine(x + 7, y + 7, x + 31, y + 31, 2, colors[SADDLE_BROWN]);
        }
    }
    for (int i = 0; i < MAX_PASS; i++) {
        if (!pass[i].active) continue;
        int cx = px(pass[i].col) + 19, y = py(pass[i].row);
        DrawCircle(cx, y + 28, 4.5f, colors[PEACH_PUFF]);
        DrawLine(cx, y + 23, cx, y + 12, 3, colors[BLUE]);
        DrawLine(cx - 8, y + 19, cx + 8, y + 24, 2, colors[BLACK]);
        DrawLine(cx, y + 12, cx - 6, y + 4, 2, colors[BLACK]);
        DrawLine(cx, y + 12, cx + 6, y + 4, 2, colors[BLACK]);
    }
    for (int i = 0; i < carCount; i++) drawCar(cars[i].col, cars[i].row, colors[cars[i].color], false);
    drawCar(taxi.col, taxi.row, taxi.colorType == YELLOW_TAXI ? colors[YELLOW] : colors[RED], true);
}

void GameDisplay() {
    glClearColor(0.10f, 0.13f, 0.20f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (screen == MENU) {
        DrawString(410, 620, "RUSH HOUR", colors[GOLD]);
        DrawString(350, 500, "1 - Start Game", colors[LIME_GREEN]);
        DrawString(350, 440, "2 - Leaderboard", colors[SKY_BLUE]);
        DrawString(350, 380, "3 - Exit", colors[MISTY_ROSE]);
    } else if (screen == BOARD_HS) {
        DrawString(360, 640, "TOP 5 LEADERBOARD", colors[GOLD]);
        if (hsCount == 0) DrawString(360, 500, "No scores yet!", colors[WHITE]);
        for (int i = 0; i < hsCount; i++)
            DrawString(360, 560 - i * 55, "#" + Num2Str(i + 1) + " " + hsNames[i] + " - " + Num2Str(hsScores[i]), colors[WHITE]);
        DrawString(360, 220, "M - Back", colors[SKY_BLUE]);
    } else if (screen == TAXI_SEL) {
        DrawString(360, 620, "SELECT TAXI", colors[GOLD]);
        DrawString(300, 510, "1 - Yellow (Faster, Obs -4, Car -2)", colors[YELLOW]);
        DrawString(300, 450, "2 - Red (Slower, Obs -2, Car -3)", colors[RED]);
        DrawString(300, 390, "3 - Random Color", colors[SKY_BLUE]);
    } else if (screen == NAME_IN) {
        DrawString(360, 600, "ENTER YOUR NAME", colors[GOLD]);
        DrawRectangle(330, 460, 360, 55, colors[WHITE]);
        DrawString(350, 480, playerName + "_", colors[BLACK]);
        DrawString(330, 390, "No spaces, press ENTER", colors[LIGHT_GRAY]);
    } else if (screen == PLAY) {
        drawBoardAndObjects();
        DrawString(798, 765, "RUSH HOUR", colors[GOLD]);
        DrawString(798, 710, playerName, colors[WHITE]);
        DrawString(798, 650, "Score: " + Num2Str(score), colors[LIME_GREEN]);
        DrawString(798, 600, "Time: " + timeText(timeLeft), colors[YELLOW]);
        DrawString(798, 545, "Drops: " + Num2Str(drops), colors[WHITE]);
        DrawString(798, 500, "Cars: " + Num2Str(carCount), colors[WHITE]);
        DrawString(798, 455, "Pass+: " + Num2Str(overtakes), colors[CYAN]);
        if (msgTimer > 0) DrawString(798, 390, statusMsg, colors[GOLD]);
        if (paused) DrawString(798, 330, "PAUSED", colors[RED]);
        DrawString(798, 220, "Arrows: Move", colors[LIGHT_GRAY]);
        DrawString(798, 180, "Space: Pick", colors[LIGHT_GRAY]);
        DrawString(798, 140, "P: Pause", colors[LIGHT_GRAY]);
        DrawString(798, 100, "M: Menu", colors[LIGHT_GRAY]);
    } else {
        bool won = score >= WIN_SCORE;
        DrawString(340, 600, won ? "YOU WIN! (100+)" : "TIME UP - YOU LOSE", won ? colors[LIME_GREEN] : colors[RED]);
        DrawString(360, 510, "Score: " + Num2Str(score), colors[GOLD]);
        DrawString(360, 455, madeTop5 ? "Saved to Top 5!" : "Not in Top 5.", colors[SKY_BLUE]);
        DrawString(360, 360, "ENTER - Play Again", colors[LIME_GREEN]);
        DrawString(360, 300, "M - Menu", colors[WHITE]);
    }
    glutSwapBuffers();
}

void NonPrintableKeys(int key, int x, int y) {
    (void)x; (void)y;
    if (screen != PLAY || paused) return;
    if (key == GLUT_KEY_UP) moveTaxi(0);
    if (key == GLUT_KEY_RIGHT) moveTaxi(1);
    if (key == GLUT_KEY_DOWN) moveTaxi(2);
    if (key == GLUT_KEY_LEFT) moveTaxi(3);
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y) {
    (void)x; (void)y;
    if (screen == NAME_IN) {
        if (key == 13) { if (playerName == "") playerName = "Player"; startGame(); }
        else if (key == 8 && playerName.length() > 0) playerName.erase(playerName.length() - 1);
        else if (key == KEY_ESC) screen = TAXI_SEL;
        else if (key >= 33 && key <= 126 && playerName.length() < 12) playerName += (char)key;
        glutPostRedisplay(); return;
    }
    if (key == KEY_ESC) { freeMemory(); exit(0); }
    if (screen == MENU) {
        if (key == '1') screen = TAXI_SEL;
        else if (key == '2') { loadScores(hsNames, hsScores, &hsCount); screen = BOARD_HS; }
        else if (key == '3') { freeMemory(); exit(0); }
    } else if (screen == BOARD_HS && (key == 'm' || key == 'M')) screen = MENU;
    else if (screen == TAXI_SEL) {
        if (key == '1') { taxi.colorType = YELLOW_TAXI; screen = NAME_IN; }
        else if (key == '2') { taxi.colorType = RED_TAXI; screen = NAME_IN; }
        else if (key == '3') { taxi.colorType = GetRandInRange(0, 2); screen = NAME_IN; }
    } else if (screen == PLAY) {
        if (key == ' ' && !paused) spaceAction();
        else if (key == 'p' || key == 'P') paused = !paused;
        else if (key == 'm' || key == 'M') screen = MENU;
    } else if (screen == OVER) {
        if (key == 13) startGame();
        else if (key == 'm' || key == 'M') screen = MENU;
    }
    glutPostRedisplay();
}

void Timer(int unused) {
    (void)unused;
    if (screen == PLAY && !paused) {
        timeLeft -= TICK_MS;
        if (timeLeft <= 0) { timeLeft = 0; updateHighScores(playerName, score); screen = OVER; }
        else {
            if (taxi.cooldown > 0) taxi.cooldown -= TICK_MS;
            if (msgTimer > 0) msgTimer -= TICK_MS;
            for (int i = 0; i < NUM_OBS; i++) if (obs[i].cooldown > 0) obs[i].cooldown -= TICK_MS;
            for (int i = 0; i < MAX_PASS; i++) if (pass[i].cooldown > 0) pass[i].cooldown -= TICK_MS;
            for (int i = 0; i < carCount; i++) {
                if (cars[i].cooldown > 0) cars[i].cooldown -= TICK_MS;
                if (cars[i].overtakeCD > 0) cars[i].overtakeCD -= TICK_MS;
            }
            if ((carTimer += TICK_MS) >= carDelay) { carTimer = 0; moveTraffic(); }
        }
    }
    glutTimerFunc(TICK_MS, Timer, 0);
    glutPostRedisplay();
}

void MouseMoved(int x, int y) { (void)x; (void)y; }
void MousePressedAndMoved(int x, int y) { (void)x; (void)y; }
void MouseClicked(int button, int state, int x, int y) { (void)button; (void)state; (void)x; (void)y; }

int main(int argc, char* argv[]) {
    InitRandomizer(); createMemory(); loadScores(hsNames, hsScores, &hsCount);
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(1020, 840);
    glutCreateWindow("Rush Hour - Department of Computing");
    SetCanvasSize(1020, 840);
    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutPassiveMotionFunc(MouseMoved);
    glutMotionFunc(MousePressedAndMoved);
    glutTimerFunc(TICK_MS, Timer, 0);
    glutMainLoop();
    freeMemory();
    return 0;
}
