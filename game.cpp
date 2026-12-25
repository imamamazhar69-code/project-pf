// ============================================================
//  Names:       Imama Mazhar, Hania Khalid
//  Roll Nos:    260201047, 260201077
//  Section:     B
//  Course:      Programming Fundamentals (CS07) - Fall 2026
//  File:        game.cpp  -  Rush Hour Game
// ============================================================

#include "util.h"
#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>

using namespace std;

// ============================================================
//  CONSTANTS & ENUMS
// ============================================================
const int WIN_WIDTH  = 1020;
const int WIN_HEIGHT = 840;

const int BOARD_SIZE = 20;
const int CELL_SIZE  = 38;          // 20 * 38 = 760 x 760 px board
const int BOARD_X    = 25;          // left margin
const int BOARD_Y    = 40;          // bottom margin
const int HUD_X      = 805;         // right-side status panel

const int GAME_DURATION_MS = 180000; // 3 minutes = 180,000 ms
const int WIN_SCORE        = 100;
const int MAX_LEADERBOARD  = 5;
const int TARGET_BUILDINGS = 140;    // 35% of 400 cells
const int NUM_TREES        = 6;
const int NUM_BOXES        = 6;
const int INITIAL_CARS     = 4;
const int MIN_PASSENGERS   = 3;
const int MAX_PASSENGERS   = 5;

enum CellType {
    CELL_ROAD     = 0,
    CELL_BUILDING = 1,
    CELL_TREE     = 2,
    CELL_BOX      = 3
};

enum GameState {
    STATE_MENU = 0,
    STATE_LEADERBOARD,
    STATE_TAXI_SELECT,
    STATE_NAME_INPUT,
    STATE_PLAYING,
    STATE_GAME_OVER
};

enum TaxiColor {
    TAXI_YELLOW = 0,
    TAXI_RED    = 1
};

struct Passenger {
    int row;
    int col;
    bool active;
};

struct TrafficCar {
    int row;
    int col;
    int dir;            // 0=up, 1=right, 2=down, 3=left
    int colorIndex;     // never RED or YELLOW
    int lastOvertakeMs; // prevents awarding multiple points for the same pass
};

// ============================================================
//  DYNAMICALLY ALLOCATED GAME DATA & STATE
// ============================================================
int** board = NULL;                  // 20x20 dynamic grid
Passenger* passengers = NULL;        // dynamic array of size MAX_PASSENGERS
TrafficCar* trafficCars = NULL;      // dynamic array of traffic cars
int numTrafficCars = 0;
int trafficCapacity = 0;

int* topScores = NULL;               // dynamic array of size 5
string* topNames = NULL;             // dynamic array of size 5
int leaderboardCount = 0;

GameState currentState = STATE_MENU;
TaxiColor playerTaxiColor = TAXI_YELLOW;
string playerName = "";
string statusMessage = "Pick up a passenger with SPACE!";
int statusMsgExpireMs = 0;

// Player state
int taxiRow = 0;
int taxiCol = 0;
int taxiDir = 1; // 0=up, 1=right, 2=down, 3=left
int score = 0;
int passengersDropped = 0;
bool hasPassenger = false;
int destRow = -1;
int destCol = -1;

// Movement & timing
bool autoMode = false;
bool isPaused = false;
int pauseStartMs = 0;
bool keyHeld[4] = { false, false, false, false }; // left, right, up, down
int gameStartMs = 0;
int remainingMs = GAME_DURATION_MS;
int lastTaxiMoveMs = 0;
int lastCarMoveMs = 0;
int lastHitPenaltyMs = 0;
int carMoveIntervalMs = 420;
bool leaderboardUpdated = false;

// Auto-mode shortest path cache (for visualization & stepping)
int* autoPathRows = NULL;
int* autoPathCols = NULL;
int autoPathLen = 0;

// Non-red, non-yellow car color palette
const int CAR_PALETTE_SIZE = 6;
int carPalette[CAR_PALETTE_SIZE] = {
    BLUE, LIME_GREEN, DEEP_SKY_BLUE, PURPLE, MEDIUM_SEA_GREEN, TEAL
};

// ============================================================
//  FORWARD DECLARATIONS
// ============================================================
void cleanupMemory();
void loadLeaderboard(int* scores, string* names, int* count);
void saveLeaderboard(const int* scores, const string* names, int count);
void updateLeaderboard(int newScore, const string& name);
void initNewGame();
void generateBoard();
bool isInsideBoard(int r, int c);
bool isRoadOnly(int r, int c);
bool checkAllRoadsConnected(int** grid, bool allowObstacles);
void placeObstacles();
void spawnPassenger(int slot);
int countWaitingPassengers();
void addTrafficCar();
void setStatusMessage(const string& msg, int durationMs);
void drawText(float x, float y, const string& str, float* color, void* font);
void computeAutoPath(int startR, int startC, int targetR, int targetC, bool avoidCars);
bool findNearestPassengerTarget(int* outRow, int* outCol, int* outPassIdx);
void attemptPlayerMove(int dRow, int dCol, int dirCode);
void handlePickupOrDropoff();
void moveTrafficCars(int nowMs);
void stepAutoMode(int nowMs);

// ============================================================
//  COORDINATE & TEXT HELPERS
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Convert grid (row, col) where row 0 is TOP to OpenGL bottom-left pixel (x, y)
void cellToPixel(int row, int col, int* px, int* py) {
    *px = BOARD_X + col * CELL_SIZE;
    *py = BOARD_Y + (BOARD_SIZE - 1 - row) * CELL_SIZE;
}

void drawText(float x, float y, const string& str, float* color,
              void* font = GLUT_BITMAP_HELVETICA_18) {
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_TEXTURE_2D);
    if (color) {
        glColor3fv(color);
    }
    glRasterPos2f(x, y);
    for (int i = 0; i < (int)str.size(); i++) {
        glutBitmapCharacter(font, str[i]);
    }
    glPopMatrix();
}

void setStatusMessage(const string& msg, int durationMs) {
    statusMessage = msg;
    statusMsgExpireMs = glutGet(GLUT_ELAPSED_TIME) + durationMs;
}

// ============================================================
//  MEMORY MANAGEMENT
// ============================================================
void allocateBaseMemory() {
    if (board == NULL) {
        board = new int*[BOARD_SIZE];
        for (int r = 0; r < BOARD_SIZE; r++) {
            board[r] = new int[BOARD_SIZE];
        }
    }
    if (passengers == NULL) {
        passengers = new Passenger[MAX_PASSENGERS];
    }
    if (topScores == NULL) {
        topScores = new int[MAX_LEADERBOARD];
        topNames = new string[MAX_LEADERBOARD];
    }
    if (autoPathRows == NULL) {
        autoPathRows = new int[BOARD_SIZE * BOARD_SIZE];
        autoPathCols = new int[BOARD_SIZE * BOARD_SIZE];
    }
}

void cleanupMemory() {
    if (board != NULL) {
        for (int r = 0; r < BOARD_SIZE; r++) {
            delete[] board[r];
        }
        delete[] board;
        board = NULL;
    }
    delete[] passengers;
    passengers = NULL;

    delete[] trafficCars;
    trafficCars = NULL;

    delete[] topScores;
    topScores = NULL;
    delete[] topNames;
    topNames = NULL;

    delete[] autoPathRows;
    autoPathRows = NULL;
    delete[] autoPathCols;
    autoPathCols = NULL;
}

// ============================================================
//  FILE HANDLING: LEADERBOARD (highscores.txt)
// ============================================================
void loadLeaderboard(int* scores, string* names, int* count) {
    *count = 0;
    for (int i = 0; i < MAX_LEADERBOARD; i++) {
        scores[i] = 0;
        names[i] = "";
    }

    ifstream inFile("highscores.txt");
    if (!inFile.is_open()) {
        return; // first time playing: empty leaderboard
    }

    int s;
    string n;
    while (*count < MAX_LEADERBOARD && (inFile >> s)) {
        getline(inFile >> ws, n);
        if (!n.empty()) {
            scores[*count] = s;
            names[*count] = n;
            (*count)++;
        }
    }
    inFile.close();
}

void saveLeaderboard(const int* scores, const string* names, int count) {
    ofstream outFile("highscores.txt");
    if (!outFile.is_open()) {
        return;
    }
    for (int i = 0; i < count; i++) {
        outFile << scores[i] << " " << names[i] << "\n";
    }
    outFile.close();
}

void updateLeaderboard(int newScore, const string& name) {
    string cleanName = name.empty() ? "Driver" : name;

    if (leaderboardCount < MAX_LEADERBOARD) {
        topScores[leaderboardCount] = newScore;
        topNames[leaderboardCount] = cleanName;
        leaderboardCount++;
    } else if (newScore > topScores[MAX_LEADERBOARD - 1]) {
        // Replace lowest score
        topScores[MAX_LEADERBOARD - 1] = newScore;
        topNames[MAX_LEADERBOARD - 1] = cleanName;
    } else {
        return;
    }

    // Sort descending by score
    for (int i = 0; i < leaderboardCount - 1; i++) {
        for (int j = i + 1; j < leaderboardCount; j++) {
            if (topScores[j] > topScores[i]) {
                int tmpS = topScores[i];
                topScores[i] = topScores[j];
                topScores[j] = tmpS;

                string tmpN = topNames[i];
                topNames[i] = topNames[j];
                topNames[j] = tmpN;
            }
        }
    }

    saveLeaderboard(topScores, topNames, leaderboardCount);
}

// ============================================================
//  BOARD GENERATION & ENTITY PLACEMENT
// ============================================================
bool isInsideBoard(int r, int c) {
    return (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE);
}

bool isRoadOnly(int r, int c) {
    return isInsideBoard(r, c) && board[r][c] == CELL_ROAD;
}

// BFS connectivity check ensuring all corners & road cells are reachable from (0,0)
bool checkAllRoadsConnected(int** grid, bool allowObstacles) {
    bool visited[BOARD_SIZE][BOARD_SIZE];
    int qR[BOARD_SIZE * BOARD_SIZE];
    int qC[BOARD_SIZE * BOARD_SIZE];

    int totalTraversable = 0;
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            visited[r][c] = false;
            bool passable = (grid[r][c] == CELL_ROAD) ||
                            (allowObstacles && (grid[r][c] == CELL_TREE || grid[r][c] == CELL_BOX));
            if (passable) {
                totalTraversable++;
            }
        }
    }

    if (grid[0][0] != CELL_ROAD) {
        return false;
    }

    int head = 0, tail = 0;
    qR[tail] = 0;
    qC[tail] = 0;
    tail++;
    visited[0][0] = true;

    int dr[4] = { -1, 0, 1, 0 };
    int dc[4] = { 0, 1, 0, -1 };
    int reached = 0;

    while (head < tail) {
        int r = qR[head];
        int c = qC[head];
        head++;
        reached++;

        for (int d = 0; d < 4; d++) {
            int nr = r + dr[d];
            int nc = c + dc[d];
            if (!isInsideBoard(nr, nc) || visited[nr][nc]) {
                continue;
            }
            bool passable = (grid[nr][nc] == CELL_ROAD) ||
                            (allowObstacles && (grid[nr][nc] == CELL_TREE || grid[nr][nc] == CELL_BOX));
            if (passable) {
                visited[nr][nc] = true;
                qR[tail] = nr;
                qC[tail] = nc;
                tail++;
            }
        }
    }

    // Verify all 4 corners and all traversable cells were reached
    bool cornersOk = visited[0][0] && visited[0][BOARD_SIZE - 1] &&
                     visited[BOARD_SIZE - 1][0] && visited[BOARD_SIZE - 1][BOARD_SIZE - 1];
    return cornersOk && (reached == totalTraversable);
}

bool isProtectedCornerCell(int r, int c) {
    if ((r == 0 && c == 0) || (r == 0 && c == 1) || (r == 1 && c == 0)) return true;
    if (r == 0 && c == BOARD_SIZE - 1) return true;
    if (r == BOARD_SIZE - 1 && c == 0) return true;
    if (r == BOARD_SIZE - 1 && c == BOARD_SIZE - 1) return true;
    return false;
}

void generateBoard() {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            board[r][c] = CELL_ROAD;
        }
    }

    int buildingsPlaced = 0;
    int attempts = 0;

    // Place city-block strips and single buildings up to exact 35% (140 cells)
    while (buildingsPlaced < TARGET_BUILDINGS && attempts < 8000) {
        attempts++;
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        int len = 1 + (rand() % 4);
        int horiz = rand() % 2;

        // Try placing a small strip for attractive street-like layout
        int changedR[4], changedC[4], changedCount = 0;
        for (int k = 0; k < len && buildingsPlaced + changedCount < TARGET_BUILDINGS; k++) {
            int cr = horiz ? r : r + k;
            int cc = horiz ? c + k : c;
            if (!isInsideBoard(cr, cc) || isProtectedCornerCell(cr, cc) || board[cr][cc] != CELL_ROAD) {
                break;
            }
            board[cr][cc] = CELL_BUILDING;
            changedR[changedCount] = cr;
            changedC[changedCount] = cc;
            changedCount++;
        }

        if (changedCount > 0) {
            if (checkAllRoadsConnected(board, true)) {
                buildingsPlaced += changedCount;
            } else {
                for (int k = 0; k < changedCount; k++) {
                    board[changedR[k]][changedC[k]] = CELL_ROAD;
                }
            }
        }
    }

    // Fallback single-cell placement if needed to reach exact 140 buildings
    while (buildingsPlaced < TARGET_BUILDINGS) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (isProtectedCornerCell(r, c) || board[r][c] != CELL_ROAD) {
            continue;
        }
        board[r][c] = CELL_BUILDING;
        if (checkAllRoadsConnected(board, true)) {
            buildingsPlaced++;
        } else {
            board[r][c] = CELL_ROAD;
        }
    }

    placeObstacles();
}

void placeObstacles() {
    int placedTrees = 0;
    int placedBoxes = 0;
    int guard = 0;

    while ((placedTrees < NUM_TREES || placedBoxes < NUM_BOXES) && guard < 3000) {
        guard++;
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (isProtectedCornerCell(r, c) || board[r][c] != CELL_ROAD) {
            continue;
        }
        int type = (placedTrees < NUM_TREES) ? CELL_TREE : CELL_BOX;
        board[r][c] = type;
        // Ensure roads remain connected even around obstacles
        if (checkAllRoadsConnected(board, false)) {
            if (type == CELL_TREE) placedTrees++;
            else placedBoxes++;
        } else {
            board[r][c] = CELL_ROAD;
        }
    }
}

bool isCellOccupiedByCar(int r, int c) {
    if (r == taxiRow && c == taxiCol) return true;
    for (int i = 0; i < numTrafficCars; i++) {
        if (trafficCars[i].row == r && trafficCars[i].col == c) {
            return true;
        }
    }
    return false;
}

bool isCellOccupiedByPassenger(int r, int c) {
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (passengers[i].active && passengers[i].row == r && passengers[i].col == c) {
            return true;
        }
    }
    return false;
}

void spawnPassenger(int slot) {
    if (slot < 0 || slot >= MAX_PASSENGERS) return;
    for (int tries = 0; tries < 1000; tries++) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (board[r][c] != CELL_ROAD) continue;
        if (isCellOccupiedByCar(r, c)) continue;
        if (isCellOccupiedByPassenger(r, c)) continue;
        if (hasPassenger && r == destRow && c == destCol) continue;

        passengers[slot].row = r;
        passengers[slot].col = c;
        passengers[slot].active = true;
        return;
    }
}

int countWaitingPassengers() {
    int cnt = 0;
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (passengers[i].active) cnt++;
    }
    return cnt;
}

void addTrafficCar() {
    if (numTrafficCars >= trafficCapacity) {
        int newCap = (trafficCapacity == 0) ? 8 : trafficCapacity * 2;
        TrafficCar* newArr = new TrafficCar[newCap];
        for (int i = 0; i < numTrafficCars; i++) {
            newArr[i] = trafficCars[i];
        }
        delete[] trafficCars;
        trafficCars = newArr;
        trafficCapacity = newCap;
    }

    for (int tries = 0; tries < 1000; tries++) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (board[r][c] != CELL_ROAD) continue;
        if (r <= 1 && c <= 1) continue; // keep start area clear
        if (isCellOccupiedByCar(r, c)) continue;
        if (isCellOccupiedByPassenger(r, c)) continue;

        trafficCars[numTrafficCars].row = r;
        trafficCars[numTrafficCars].col = c;
        trafficCars[numTrafficCars].dir = rand() % 4;
        trafficCars[numTrafficCars].colorIndex = carPalette[numTrafficCars % CAR_PALETTE_SIZE];
        trafficCars[numTrafficCars].lastOvertakeMs = -5000;
        numTrafficCars++;
        return;
    }
}

void initNewGame() {
    generateBoard();

    taxiRow = 0;
    taxiCol = 0;
    taxiDir = 1;
    score = 0;
    passengersDropped = 0;
    hasPassenger = false;
    destRow = -1;
    destCol = -1;
    autoMode = false;
    isPaused = false;
    pauseStartMs = 0;
    autoPathLen = 0;

    for (int i = 0; i < 4; i++) keyHeld[i] = false;

    numTrafficCars = 0;
    carMoveIntervalMs = 420;
    for (int i = 0; i < INITIAL_CARS; i++) {
        addTrafficCar();
    }

    for (int i = 0; i < MAX_PASSENGERS; i++) {
        passengers[i].active = false;
    }
    int initialPassengers = 4; // always between 3 and 5
    for (int i = 0; i < initialPassengers; i++) {
        spawnPassenger(i);
    }

    int now = glutGet(GLUT_ELAPSED_TIME);
    gameStartMs = now;
    remainingMs = GAME_DURATION_MS;
    lastTaxiMoveMs = now;
    lastCarMoveMs = now;
    lastHitPenaltyMs = now - 2000;
    leaderboardUpdated = false;
    setStatusMessage("Go! Pick up a passenger with SPACE.", 3500);
}

// ============================================================
//  SHORTEST PATH (BFS) FOR AUTO MODE
// ============================================================
void computeAutoPath(int startR, int startC, int targetR, int targetC, bool avoidCars) {
    autoPathLen = 0;
    if (!isInsideBoard(targetR, targetC)) return;
    if (startR == targetR && startC == targetC) return;

    bool visited[BOARD_SIZE][BOARD_SIZE];
    int parentR[BOARD_SIZE][BOARD_SIZE];
    int parentC[BOARD_SIZE][BOARD_SIZE];
    int qR[BOARD_SIZE * BOARD_SIZE];
    int qC[BOARD_SIZE * BOARD_SIZE];

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            visited[r][c] = false;
            parentR[r][c] = -1;
            parentC[r][c] = -1;
        }
    }

    int head = 0, tail = 0;
    qR[tail] = startR;
    qC[tail] = startC;
    tail++;
    visited[startR][startC] = true;

    int dr[4] = { -1, 0, 1, 0 };
    int dc[4] = { 0, 1, 0, -1 };
    bool found = false;

    while (head < tail) {
        int r = qR[head];
        int c = qC[head];
        head++;

        if (r == targetR && c == targetC) {
            found = true;
            break;
        }

        for (int d = 0; d < 4; d++) {
            int nr = r + dr[d];
            int nc = c + dc[d];
            if (!isRoadOnly(nr, nc) || visited[nr][nc]) continue;
            if (isCellOccupiedByPassenger(nr, nc)) continue;

            if (avoidCars) {
                bool carBlocked = false;
                for (int i = 0; i < numTrafficCars; i++) {
                    if (trafficCars[i].row == nr && trafficCars[i].col == nc) {
                        carBlocked = true;
                        break;
                    }
                }
                if (carBlocked) continue;
            }

            visited[nr][nc] = true;
            parentR[nr][nc] = r;
            parentC[nr][nc] = c;
            qR[tail] = nr;
            qC[tail] = nc;
            tail++;
        }
    }

    if (!found) return;

    // Reconstruct path in reverse into temp buffer, then reverse into autoPathRows/Cols
    int revR[BOARD_SIZE * BOARD_SIZE];
    int revC[BOARD_SIZE * BOARD_SIZE];
    int count = 0;
    int cr = targetR, cc = targetC;
    while (!(cr == startR && cc == startC) && count < BOARD_SIZE * BOARD_SIZE) {
        revR[count] = cr;
        revC[count] = cc;
        count++;
        int pr = parentR[cr][cc];
        int pc = parentC[cr][cc];
        cr = pr;
        cc = pc;
    }

    for (int i = 0; i < count; i++) {
        autoPathRows[i] = revR[count - 1 - i];
        autoPathCols[i] = revC[count - 1 - i];
    }
    autoPathLen = count;
}

bool findNearestPassengerTarget(int* outRow, int* outCol, int* outPassIdx) {
    int bestDist = 999999;
    bool found = false;
    int dr[4] = { -1, 0, 1, 0 };
    int dc[4] = { 0, 1, 0, -1 };

    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (!passengers[i].active) continue;
        for (int d = 0; d < 4; d++) {
            int ar = passengers[i].row + dr[d];
            int ac = passengers[i].col + dc[d];
            if (!isRoadOnly(ar, ac) || isCellOccupiedByPassenger(ar, ac)) continue;
            int manhattan = abs(ar - taxiRow) + abs(ac - taxiCol);
            if (manhattan < bestDist) {
                bestDist = manhattan;
                *outRow = ar;
                *outCol = ac;
                *outPassIdx = i;
                found = true;
            }
        }
    }
    return found;
}

// ============================================================
//  GAMEPLAY LOGIC: MOVEMENT, COLLISIONS, PICKUP & DROPOFF
// ============================================================
void checkOvertakeBonus(int nowMs) {
    for (int i = 0; i < numTrafficCars; i++) {
        int dist = abs(taxiRow - trafficCars[i].row) + abs(taxiCol - trafficCars[i].col);
        if (dist == 1 && (nowMs - trafficCars[i].lastOvertakeMs) > 1500) {
            trafficCars[i].lastOvertakeMs = nowMs;
            score += 1;
            setStatusMessage("Overtake! +1 point", 1400);
        }
    }
}

void attemptPlayerMove(int dRow, int dCol, int dirCode) {
    if (currentState != STATE_PLAYING) return;

    int now = glutGet(GLUT_ELAPSED_TIME);
    int moveInterval = (playerTaxiColor == TAXI_YELLOW) ? 75 : 145;
    if (now - lastTaxiMoveMs < moveInterval) {
        return;
    }

    taxiDir = dirCode;
    int nr = taxiRow + dRow;
    int nc = taxiCol + dCol;

    if (!isInsideBoard(nr, nc)) {
        lastTaxiMoveMs = now;
        return;
    }

    int cell = board[nr][nc];
    if (cell == CELL_BUILDING) {
        lastTaxiMoveMs = now;
        return;
    }

    // Hit tree or box obstacle
    if (cell == CELL_TREE || cell == CELL_BOX) {
        if (now - lastHitPenaltyMs > 350) {
            int penalty = (playerTaxiColor == TAXI_YELLOW) ? 4 : 2;
            score -= penalty;
            lastHitPenaltyMs = now;
            setStatusMessage("Hit obstacle! -" + Num2Str(penalty) + " pts", 1500);
        }
        lastTaxiMoveMs = now;
        return;
    }

    // Hit waiting passenger
    if (isCellOccupiedByPassenger(nr, nc)) {
        if (now - lastHitPenaltyMs > 350) {
            score -= 5;
            lastHitPenaltyMs = now;
            setStatusMessage("Hit a passenger! -5 pts", 1500);
        }
        lastTaxiMoveMs = now;
        return;
    }

    // Hit another car
    for (int i = 0; i < numTrafficCars; i++) {
        if (trafficCars[i].row == nr && trafficCars[i].col == nc) {
            if (now - lastHitPenaltyMs > 350) {
                int penalty = (playerTaxiColor == TAXI_YELLOW) ? 2 : 3;
                score -= penalty;
                trafficCars[i].lastOvertakeMs = now;
                lastHitPenaltyMs = now;
                setStatusMessage("Hit another car! -" + Num2Str(penalty) + " pts", 1500);
            }
            lastTaxiMoveMs = now;
            return;
        }
    }

    // Valid road move
    taxiRow = nr;
    taxiCol = nc;
    lastTaxiMoveMs = now;
    checkOvertakeBonus(now);
}

void generateDestination(int pickupR, int pickupC) {
    for (int tries = 0; tries < 2000; tries++) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (board[r][c] != CELL_ROAD) continue;
        if (r == pickupR && c == pickupC) continue;
        if (r == taxiRow && c == taxiCol) continue;
        if (isCellOccupiedByPassenger(r, c)) continue;
        destRow = r;
        destCol = c;
        return;
    }
}

void handlePickupOrDropoff() {
    if (currentState != STATE_PLAYING) return;

    if (!hasPassenger) {
        // Look for an adjacent waiting passenger
        for (int i = 0; i < MAX_PASSENGERS; i++) {
            if (!passengers[i].active) continue;
            int dist = abs(passengers[i].row - taxiRow) + abs(passengers[i].col - taxiCol);
            if (dist <= 1) {
                int pR = passengers[i].row;
                int pC = passengers[i].col;
                passengers[i].active = false;
                hasPassenger = true;
                generateDestination(pR, pC);
                // Keep at least 3 waiting passengers on board
                if (countWaitingPassengers() < MIN_PASSENGERS) {
                    spawnPassenger(i);
                }
                setStatusMessage("Passenger picked up! Go to GREEN cell.", 3000);
                return;
            }
        }
        setStatusMessage("Move next to a passenger to pick up!", 1500);
    } else {
        // Must reach exact desired destination
        if (taxiRow == destRow && taxiCol == destCol) {
            hasPassenger = false;
            destRow = -1;
            destCol = -1;
            score += 10;
            passengersDropped++;

            // Ensure 3 to 5 passengers are waiting on board
            for (int i = 0; i < MAX_PASSENGERS && countWaitingPassengers() < 4; i++) {
                if (!passengers[i].active) {
                    spawnPassenger(i);
                }
            }

            // Every 2 drop-offs: add 1 car & increase car speed
            if (passengersDropped % 2 == 0) {
                addTrafficCar();
                carMoveIntervalMs -= 45;
                if (carMoveIntervalMs < 140) carMoveIntervalMs = 140;
                setStatusMessage("Dropped! +10 pts | +1 Car & Faster Traffic!", 3000);
            } else {
                setStatusMessage("Passenger dropped! +10 points!", 2500);
            }
        } else {
            setStatusMessage("Drop only at the GREEN destination!", 1800);
        }
    }
}

void moveTrafficCars(int nowMs) {
    if (nowMs - lastCarMoveMs < carMoveIntervalMs) return;
    lastCarMoveMs = nowMs;

    int dr[4] = { -1, 0, 1, 0 };
    int dc[4] = { 0, 1, 0, -1 };

    for (int i = 0; i < numTrafficCars; i++) {
        // Build candidate directions: try current direction first, then turns, then reverse
        int candidates[4] = {
            trafficCars[i].dir,
            (trafficCars[i].dir + 1) % 4,
            (trafficCars[i].dir + 3) % 4,
            (trafficCars[i].dir + 2) % 4
        };
        // Randomly swap left/right turn priority
        if (rand() % 2 == 0) {
            int tmp = candidates[1];
            candidates[1] = candidates[2];
            candidates[2] = tmp;
        }
        // Occasionally turn at intersections
        if (rand() % 5 == 0) {
            int tmp = candidates[0];
            candidates[0] = candidates[1];
            candidates[1] = tmp;
        }

        for (int k = 0; k < 4; k++) {
            int d = candidates[k];
            int nr = trafficCars[i].row + dr[d];
            int nc = trafficCars[i].col + dc[d];

            if (!isRoadOnly(nr, nc)) continue;
            if (isCellOccupiedByPassenger(nr, nc)) continue;

            // Avoid colliding with other traffic cars
            bool otherCar = false;
            for (int j = 0; j < numTrafficCars; j++) {
                if (j != i && trafficCars[j].row == nr && trafficCars[j].col == nc) {
                    otherCar = true;
                    break;
                }
            }
            if (otherCar) continue;

            // Check collision with player's taxi
            if (nr == taxiRow && nc == taxiCol) {
                if (nowMs - lastHitPenaltyMs > 500) {
                    int penalty = (playerTaxiColor == TAXI_YELLOW) ? 2 : 3;
                    score -= penalty;
                    trafficCars[i].lastOvertakeMs = nowMs;
                    lastHitPenaltyMs = nowMs;
                    setStatusMessage("Traffic collision! -" + Num2Str(penalty) + " pts", 1500);
                }
                continue; // try another lane so traffic keeps moving
            }

            trafficCars[i].row = nr;
            trafficCars[i].col = nc;
            trafficCars[i].dir = d;
            break;
        }
    }
}

void stepAutoMode(int nowMs) {
    if (!autoMode || currentState != STATE_PLAYING) return;

    int targetR = -1, targetC = -1, passIdx = -1;
    if (hasPassenger) {
        if (taxiRow == destRow && taxiCol == destCol) {
            handlePickupOrDropoff();
            autoPathLen = 0;
            return;
        }
        targetR = destRow;
        targetC = destCol;
    } else {
        // Check if already adjacent to a passenger
        for (int i = 0; i < MAX_PASSENGERS; i++) {
            if (passengers[i].active &&
                abs(passengers[i].row - taxiRow) + abs(passengers[i].col - taxiCol) <= 1) {
                handlePickupOrDropoff();
                autoPathLen = 0;
                return;
            }
        }
        if (!findNearestPassengerTarget(&targetR, &targetC, &passIdx)) {
            return;
        }
    }

    computeAutoPath(taxiRow, taxiCol, targetR, targetC, true);
    if (autoPathLen == 0) {
        computeAutoPath(taxiRow, taxiCol, targetR, targetC, false);
    }

    if (autoPathLen > 0) {
        int nextR = autoPathRows[0];
        int nextC = autoPathCols[0];
        int dRow = nextR - taxiRow;
        int dCol = nextC - taxiCol;
        int dirCode = taxiDir;
        if (dRow == -1) dirCode = 0;
        else if (dCol == 1) dirCode = 1;
        else if (dRow == 1) dirCode = 2;
        else if (dCol == -1) dirCode = 3;

        attemptPlayerMove(dRow, dCol, dirCode);
    }
}

// ============================================================
//  RENDERING FUNCTIONS
// ============================================================
void drawTree(int px, int py) {
    int cx = px + CELL_SIZE / 2;
    // Trunk
    DrawRectangle(cx - 3, py + 4, 6, 12, colors[SADDLE_BROWN]);
    // Foliage
    DrawCircle(cx, py + 22, 10, colors[FOREST_GREEN]);
    DrawCircle(cx - 5, py + 19, 7, colors[GREEN]);
    DrawCircle(cx + 5, py + 19, 7, colors[GREEN]);
}

void drawBox(int px, int py) {
    int margin = 6;
    int s = CELL_SIZE - 2 * margin;
    DrawSquare(px + margin, py + margin, s, colors[SADDLE_BROWN]);
    DrawSquare(px + margin + 2, py + margin + 2, s - 4, colors[BURLY_WOOD]);
    DrawLine(px + margin + 2, py + CELL_SIZE / 2, px + CELL_SIZE - margin - 2, py + CELL_SIZE / 2, 2, colors[SADDLE_BROWN]);
    DrawLine(px + CELL_SIZE / 2, py + margin + 2, px + CELL_SIZE / 2, py + CELL_SIZE - margin - 2, 2, colors[SADDLE_BROWN]);
}

void drawStickPassenger(int px, int py) {
    int cx = px + CELL_SIZE / 2;
    // Head
    DrawCircle(cx, py + 29, 4.5f, colors[BLACK]);
    // Body
    DrawLine(cx, py + 25, cx, py + 13, 2, colors[BLACK]);
    // Arms
    DrawLine(cx - 7, py + 21, cx + 7, py + 21, 2, colors[BLACK]);
    // Legs
    DrawLine(cx, py + 13, cx - 6, py + 5, 2, colors[BLACK]);
    DrawLine(cx, py + 13, cx + 6, py + 5, 2, colors[BLACK]);
}

void drawCarSprite(int px, int py, float* bodyColor, bool isTaxi) {
    // Rectangle body + cabin + two circles as wheels
    int bodyX = px + 5;
    int bodyY = py + 10;
    int bodyW = CELL_SIZE - 10;
    int bodyH = 13;

    // Cabin / roof
    DrawRoundRect(px + 9, py + 18, CELL_SIZE - 18, 10, bodyColor, 4.0f);
    // Main chassis
    DrawRoundRect(bodyX, bodyY, bodyW, bodyH, bodyColor, 4.0f);
    // Windshield detail
    DrawRectangle(px + 12, py + 21, CELL_SIZE - 24, 5, colors[LIGHT_STEEL_BLUE]);

    if (isTaxi) {
        // Taxi roof sign
        DrawRectangle(px + CELL_SIZE / 2 - 4, py + 28, 8, 4, colors[WHITE]);
        DrawRectangle(px + CELL_SIZE / 2 - 2, py + 29, 4, 2, colors[BLACK]);
    }

    // Two wheel circles
    DrawCircle(px + 11, py + 9, 4.5f, colors[BLACK]);
    DrawCircle(px + CELL_SIZE - 11, py + 9, 4.5f, colors[BLACK]);
    DrawCircle(px + 11, py + 9, 2.0f, colors[SILVER]);
    DrawCircle(px + CELL_SIZE - 11, py + 9, 2.0f, colors[SILVER]);
}

void drawBoard() {
    // Board border background
    DrawRectangle(BOARD_X - 3, BOARD_Y - 3,
                  BOARD_SIZE * CELL_SIZE + 6, BOARD_SIZE * CELL_SIZE + 6,
                  colors[DARK_GRAY]);

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int px, py;
            cellToPixel(r, c, &px, &py);

            if (board[r][c] == CELL_BUILDING) {
                DrawSquare(px, py, CELL_SIZE, colors[BLACK]);
                // Subtle architectural border inside building
                DrawRectangle(px + 3, py + 3, CELL_SIZE - 6, CELL_SIZE - 6, colors[BLACKO]);
            } else {
                // White road
                DrawSquare(px, py, CELL_SIZE, colors[WHITE]);
            }
        }
    }

    // Highlight GREEN destination when carrying a passenger
    if (hasPassenger && isInsideBoard(destRow, destCol)) {
        int px, py;
        cellToPixel(destRow, destCol, &px, &py);
        DrawSquare(px + 1, py + 1, CELL_SIZE - 2, colors[GREEN]);
        DrawSquare(px + 5, py + 5, CELL_SIZE - 10, colors[LIME_GREEN]);
        drawText(px + 5, py + 14, "DROP", colors[BLACK], GLUT_BITMAP_HELVETICA_10);
    }

    // Draw grid lines (matching Figure 1)
    for (int i = 0; i <= BOARD_SIZE; i++) {
        int x = BOARD_X + i * CELL_SIZE;
        DrawLine(x, BOARD_Y, x, BOARD_Y + BOARD_SIZE * CELL_SIZE, 1, colors[GRAY]);
        int y = BOARD_Y + i * CELL_SIZE;
        DrawLine(BOARD_X, y, BOARD_X + BOARD_SIZE * CELL_SIZE, y, 1, colors[GRAY]);
    }

    // Draw shortest-path preview in AUTO mode
    if (autoMode && autoPathLen > 0) {
        for (int i = 0; i < autoPathLen; i++) {
            int px, py;
            cellToPixel(autoPathRows[i], autoPathCols[i], &px, &py);
            DrawCircle(px + CELL_SIZE / 2, py + CELL_SIZE / 2, 4.0f, colors[DEEP_SKY_BLUE]);
        }
    }

    // Draw obstacles (trees & boxes)
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int px, py;
            cellToPixel(r, c, &px, &py);
            if (board[r][c] == CELL_TREE) {
                drawTree(px, py);
            } else if (board[r][c] == CELL_BOX) {
                drawBox(px, py);
            }
        }
    }

    // Draw waiting passengers (stick figures)
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (!passengers[i].active) continue;
        int px, py;
        cellToPixel(passengers[i].row, passengers[i].col, &px, &py);
        drawStickPassenger(px, py);
    }

    // Draw other moving cars (non-red, non-yellow)
    for (int i = 0; i < numTrafficCars; i++) {
        int px, py;
        cellToPixel(trafficCars[i].row, trafficCars[i].col, &px, &py);
        drawCarSprite(px, py, colors[trafficCars[i].colorIndex], false);
    }

    // Draw player's taxi on top
    int tPx, tPy;
    cellToPixel(taxiRow, taxiCol, &tPx, &tPy);
    float* tCol = (playerTaxiColor == TAXI_YELLOW) ? colors[GOLD] : colors[RED];
    drawCarSprite(tPx, tPy, tCol, true);
}

void drawHUD() {
    DrawRoundRect(HUD_X - 8, BOARD_Y, 212, BOARD_SIZE * CELL_SIZE, colors[DARK_SLATE_GRAY], 10.0f);

    drawText(HUD_X + 12, 765, "RUSH HOUR", colors[GOLD], GLUT_BITMAP_TIMES_ROMAN_24);
    DrawLine(HUD_X, 750, HUD_X + 195, 750, 2, colors[SILVER]);

    string shortName = playerName.empty() ? "Driver" : playerName;
    if (shortName.size() > 14) shortName = shortName.substr(0, 14);
    drawText(HUD_X + 4, 720, "Driver: " + shortName, colors[WHITE]);

    string taxiLabel = (playerTaxiColor == TAXI_YELLOW) ? "Yellow (Fast)" : "Red (Standard)";
    float* taxiCol = (playerTaxiColor == TAXI_YELLOW) ? colors[YELLOW] : colors[TOMATO];
    drawText(HUD_X + 4, 688, "Taxi: " + taxiLabel, taxiCol);

    int secs = (remainingMs + 999) / 1000;
    if (secs < 0) secs = 0;
    int mins = secs / 60;
    int remS = secs % 60;
    string timeStr = Num2Str(mins) + ":" + (remS < 10 ? "0" : "") + Num2Str(remS);
    float* timeCol = (secs <= 30) ? colors[TOMATO] : colors[CYAN];
    drawText(HUD_X + 4, 645, "Time: " + timeStr, timeCol, GLUT_BITMAP_TIMES_ROMAN_24);

    float* scoreCol = (score >= WIN_SCORE) ? colors[LIME_GREEN] : colors[WHITE];
    drawText(HUD_X + 4, 608, "Score: " + Num2Str(score) + " / 100", scoreCol, GLUT_BITMAP_TIMES_ROMAN_24);

    drawText(HUD_X + 4, 565, "Dropped: " + Num2Str(passengersDropped), colors[LIGHT_GRAY]);
    drawText(HUD_X + 4, 535, "Waiting: " + Num2Str(countWaitingPassengers()), colors[LIGHT_GRAY]);
    drawText(HUD_X + 4, 505, "Traffic Cars: " + Num2Str(numTrafficCars), colors[LIGHT_GRAY]);

    if (hasPassenger) {
        drawText(HUD_X + 4, 468, "Passenger: ONBOARD", colors[LIME_GREEN]);
        drawText(HUD_X + 4, 442, "Go to GREEN cell!", colors[LIME_GREEN], GLUT_BITMAP_HELVETICA_12);
    } else {
        drawText(HUD_X + 4, 468, "Passenger: NONE", colors[WHEAT]);
        drawText(HUD_X + 4, 442, "Find a stick figure", colors[WHEAT], GLUT_BITMAP_HELVETICA_12);
    }

    drawText(HUD_X + 4, 405, autoMode ? "AUTO Mode: ON" : "AUTO Mode: OFF",
             autoMode ? colors[CYAN] : colors[SILVER]);

    DrawLine(HUD_X, 385, HUD_X + 195, 385, 1, colors[GRAY]);
    drawText(HUD_X + 4, 355, "CONTROLS:", colors[GOLD]);
    drawText(HUD_X + 4, 325, "Arrows : Drive", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    drawText(HUD_X + 4, 302, "SPACE  : Pickup/Drop", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    drawText(HUD_X + 4, 279, "A      : Toggle AUTO", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    drawText(HUD_X + 4, 256, "P      : Pause/Resume", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    drawText(HUD_X + 4, 233, "M      : Main Menu", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    drawText(HUD_X + 4, 210, "ESC    : Exit", colors[WHITE], GLUT_BITMAP_HELVETICA_12);

    DrawLine(HUD_X, 195, HUD_X + 195, 195, 1, colors[GRAY]);
    drawText(HUD_X + 4, 173, "PENALTIES:", colors[TOMATO], GLUT_BITMAP_HELVETICA_12);
    drawText(HUD_X + 4, 155, "Person: -5 | Drop: +10", colors[LIGHT_GRAY], GLUT_BITMAP_HELVETICA_12);
    drawText(HUD_X + 4, 137, "Overtake: +1", colors[LIGHT_GRAY], GLUT_BITMAP_HELVETICA_12);
    if (playerTaxiColor == TAXI_YELLOW) {
        drawText(HUD_X + 4, 119, "Tree/Box: -4 | Car: -2", colors[LIGHT_GRAY], GLUT_BITMAP_HELVETICA_12);
    } else {
        drawText(HUD_X + 4, 119, "Tree/Box: -2 | Car: -3", colors[LIGHT_GRAY], GLUT_BITMAP_HELVETICA_12);
    }

    if (isPaused) {
        DrawRoundRect(BOARD_X + 220, BOARD_Y + 320, 320, 120, colors[DARK_SLATE_GRAY], 12.0f);
        drawText(BOARD_X + 325, BOARD_Y + 390, "PAUSED", colors[GOLD], GLUT_BITMAP_TIMES_ROMAN_24);
        drawText(BOARD_X + 275, BOARD_Y + 350, "Press P to Resume", colors[WHITE]);
    }

    // Live event banner at bottom of HUD
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (now < statusMsgExpireMs) {
        DrawRoundRect(HUD_X, 55, 196, 50, colors[MIDNIGHT_BLUE], 6.0f);
        drawText(HUD_X + 6, 75, statusMessage.substr(0, 27), colors[YELLOW], GLUT_BITMAP_HELVETICA_12);
    }
}

void drawMenuButton(int x, int y, int w, int h, const string& label, float* bg, float* fg) {
    DrawRoundRect(x, y, w, h, bg, 10.0f);
    drawText(x + 24, y + h / 2 - 7, label, fg, GLUT_BITMAP_TIMES_ROMAN_24);
}

void drawStartMenu() {
    DrawRoundRect(200, 120, 620, 620, colors[DARK_SLATE_GRAY], 18.0f);
    drawText(365, 670, "RUSH HOUR TAXI", colors[GOLD], GLUT_BITMAP_TIMES_ROMAN_24);
    drawText(315, 630, "Programming Fundamentals (CS07) - Fall 2026", colors[LIGHT_GRAY]);

    drawMenuButton(310, 490, 400, 70, "1. Start New Game", colors[FOREST_GREEN], colors[WHITE]);
    drawMenuButton(310, 390, 400, 70, "2. View Leaderboard", colors[ROYAL_BLUE], colors[WHITE]);
    drawMenuButton(310, 290, 400, 70, "3. Exit Game", colors[FIREBRICK], colors[WHITE]);

    drawText(315, 200, "Click a button or press 1, 2, or 3", colors[WHEAT]);
    drawText(300, 165, "Goal: Score 100+ points within 3 minutes!", colors[CYAN]);
}

void drawLeaderboardScreen() {
    DrawRoundRect(200, 120, 620, 620, colors[DARK_SLATE_GRAY], 18.0f);
    drawText(370, 670, "TOP 5 LEADERBOARD", colors[GOLD], GLUT_BITMAP_TIMES_ROMAN_24);
    DrawLine(250, 645, 770, 645, 2, colors[SILVER]);

    if (leaderboardCount == 0) {
        drawText(335, 450, "No high scores recorded yet!", colors[LIGHT_GRAY], GLUT_BITMAP_TIMES_ROMAN_24);
    } else {
        for (int i = 0; i < leaderboardCount; i++) {
            int yPos = 570 - i * 65;
            DrawRoundRect(260, yPos - 15, 500, 48, colors[MIDNIGHT_BLUE], 8.0f);
            string rowText = Num2Str(i + 1) + ".  " + topNames[i];
            drawText(285, yPos + 3, rowText, colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);
            drawText(640, yPos + 3, Num2Str(topScores[i]) + " pts", colors[YELLOW], GLUT_BITMAP_TIMES_ROMAN_24);
        }
    }

    drawMenuButton(360, 160, 300, 60, "Back to Menu (B / ESC)", colors[ROYAL_BLUE], colors[WHITE]);
}

void drawTaxiSelectScreen() {
    DrawRoundRect(180, 130, 660, 600, colors[DARK_SLATE_GRAY], 18.0f);
    drawText(365, 665, "CHOOSE YOUR TAXI", colors[GOLD], GLUT_BITMAP_TIMES_ROMAN_24);

    drawMenuButton(240, 500, 540, 80, "1. Yellow Taxi  (Faster | Obstacle -4, Car -2)", colors[DARK_GOLDEN_ROD], colors[WHITE]);
    drawMenuButton(240, 390, 540, 80, "2. Red Taxi     (Slower | Obstacle -2, Car -3)", colors[FIREBRICK], colors[WHITE]);
    drawMenuButton(240, 280, 540, 80, "3. Random Taxi  (Assign Randomly)", colors[TEAL], colors[WHITE]);

    drawText(320, 200, "Click an option or press 1, 2, or 3", colors[WHEAT]);
    drawText(380, 165, "Press ESC to go back", colors[LIGHT_GRAY]);
}

void drawNameInputScreen() {
    DrawRoundRect(200, 180, 620, 480, colors[DARK_SLATE_GRAY], 18.0f);
    drawText(355, 590, "ENTER DRIVER NAME", colors[GOLD], GLUT_BITMAP_TIMES_ROMAN_24);

    string chosen = (playerTaxiColor == TAXI_YELLOW) ? "Selected: YELLOW TAXI" : "Selected: RED TAXI";
    float* c = (playerTaxiColor == TAXI_YELLOW) ? colors[YELLOW] : colors[TOMATO];
    drawText(370, 535, chosen, c);

    DrawRoundRect(270, 410, 480, 65, colors[WHITE], 8.0f);
    drawText(290, 434, playerName + "_", colors[BLACK], GLUT_BITMAP_TIMES_ROMAN_24);

    drawMenuButton(360, 280, 300, 65, "Start Driving (ENTER)", colors[FOREST_GREEN], colors[WHITE]);
    drawText(315, 225, "Type your name and press ENTER to begin", colors[LIGHT_GRAY]);
}

void drawGameOverScreen() {
    DrawRoundRect(200, 130, 620, 580, colors[DARK_SLATE_GRAY], 18.0f);
    bool won = (score >= WIN_SCORE);
    drawText(won ? 415 : 400, 640, won ? "YOU WIN!" : "TIME'S UP!",
             won ? colors[LIME_GREEN] : colors[TOMATO], GLUT_BITMAP_TIMES_ROMAN_24);

    drawText(340, 560, "Driver: " + (playerName.empty() ? string("Driver") : playerName), colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);
    drawText(340, 510, "Final Score: " + Num2Str(score) + " points", colors[YELLOW], GLUT_BITMAP_TIMES_ROMAN_24);
    drawText(340, 460, "Passengers Dropped: " + Num2Str(passengersDropped), colors[CYAN], GLUT_BITMAP_TIMES_ROMAN_24);
    drawText(340, 410, won ? "Target of 100+ points achieved!" : "Needed 100 points to win.",
             won ? colors[LIME_GREEN] : colors[LIGHT_GRAY]);

    drawMenuButton(310, 285, 400, 65, "1. View Leaderboard", colors[ROYAL_BLUE], colors[WHITE]);
    drawMenuButton(310, 195, 400, 65, "2. Back to Main Menu", colors[FOREST_GREEN], colors[WHITE]);
    drawText(365, 160, "Press R - Play Again", colors[WHEAT]);
}

void GameDisplay() {
    glClearColor(0.08f, 0.10f, 0.13f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (currentState == STATE_MENU) {
        drawStartMenu();
    } else if (currentState == STATE_LEADERBOARD) {
        drawLeaderboardScreen();
    } else if (currentState == STATE_TAXI_SELECT) {
        drawTaxiSelectScreen();
    } else if (currentState == STATE_NAME_INPUT) {
        drawNameInputScreen();
    } else if (currentState == STATE_PLAYING) {
        drawBoard();
        drawHUD();
    } else if (currentState == STATE_GAME_OVER) {
        drawGameOverScreen();
    }

    glutSwapBuffers();
}

// ============================================================
//  INPUT & TIMER CALLBACKS
// ============================================================
void NonPrintableKeys(int key, int x, int y) {
    if (currentState == STATE_PLAYING && !autoMode && !isPaused) {
        if (key == GLUT_KEY_LEFT) {
            keyHeld[0] = true;
            attemptPlayerMove(0, -1, 3);
        } else if (key == GLUT_KEY_RIGHT) {
            keyHeld[1] = true;
            attemptPlayerMove(0, 1, 1);
        } else if (key == GLUT_KEY_UP) {
            keyHeld[2] = true;
            attemptPlayerMove(-1, 0, 0);
        } else if (key == GLUT_KEY_DOWN) {
            keyHeld[3] = true;
            attemptPlayerMove(1, 0, 2);
        }
    }
    glutPostRedisplay();
}

void NonPrintableKeysUp(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT)  keyHeld[0] = false;
    if (key == GLUT_KEY_RIGHT) keyHeld[1] = false;
    if (key == GLUT_KEY_UP)    keyHeld[2] = false;
    if (key == GLUT_KEY_DOWN)  keyHeld[3] = false;
}

void PrintableKeys(unsigned char key, int x, int y) {
    if (currentState == STATE_MENU) {
        if (key == '1') {
            currentState = STATE_TAXI_SELECT;
        } else if (key == '2') {
            loadLeaderboard(topScores, topNames, &leaderboardCount);
            currentState = STATE_LEADERBOARD;
        } else if (key == '3' || key == KEY_ESC) {
            cleanupMemory();
            exit(0);
        }
    } else if (currentState == STATE_LEADERBOARD) {
        if (key == 'b' || key == 'B' || key == KEY_ESC || key == 13) {
            currentState = STATE_MENU;
        }
    } else if (currentState == STATE_TAXI_SELECT) {
        if (key == '1') {
            playerTaxiColor = TAXI_YELLOW;
            playerName = "";
            currentState = STATE_NAME_INPUT;
        } else if (key == '2') {
            playerTaxiColor = TAXI_RED;
            playerName = "";
            currentState = STATE_NAME_INPUT;
        } else if (key == '3') {
            playerTaxiColor = (rand() % 2 == 0) ? TAXI_YELLOW : TAXI_RED;
            playerName = "";
            currentState = STATE_NAME_INPUT;
        } else if (key == KEY_ESC) {
            currentState = STATE_MENU;
        }
    } else if (currentState == STATE_NAME_INPUT) {
        if (key == 13 || key == '\r') { // Enter
            if (playerName.empty()) playerName = "Driver";
            initNewGame();
            currentState = STATE_PLAYING;
        } else if (key == 8 || key == 127) { // Backspace
            if (!playerName.empty()) {
                playerName.erase(playerName.size() - 1);
            }
        } else if (key == KEY_ESC) {
            currentState = STATE_TAXI_SELECT;
        } else if (key >= 32 && key <= 126 && playerName.size() < 16) {
            playerName += (char)key;
        }
    } else if (currentState == STATE_PLAYING) {
        if (key == ' ' && !isPaused) {
            handlePickupOrDropoff();
        } else if (key == 'a' || key == 'A') {
            if (!isPaused) {
                autoMode = !autoMode;
                autoPathLen = 0;
                setStatusMessage(autoMode ? "AUTO mode enabled!" : "AUTO mode disabled!", 1800);
            }
        } else if (key == 'p' || key == 'P') {
            int now = glutGet(GLUT_ELAPSED_TIME);
            if (!isPaused) {
                isPaused = true;
                pauseStartMs = now;
                for (int i = 0; i < 4; i++) keyHeld[i] = false;
            } else {
                int pausedDuration = now - pauseStartMs;
                gameStartMs += pausedDuration;
                lastTaxiMoveMs += pausedDuration;
                lastCarMoveMs += pausedDuration;
                isPaused = false;
            }
        } else if (key == 'r' || key == 'R') {
            initNewGame();
            setStatusMessage("New board generated!", 1500);
        } else if (key == 'm' || key == 'M') {
            isPaused = false;
            for (int i = 0; i < 4; i++) keyHeld[i] = false;
            currentState = STATE_MENU;
        } else if (key == KEY_ESC) {
            cleanupMemory();
            exit(0);
        }
    } else if (currentState == STATE_GAME_OVER) {
        if (key == '1') {
            loadLeaderboard(topScores, topNames, &leaderboardCount);
            currentState = STATE_LEADERBOARD;
        } else if (key == 'r' || key == 'R') {
            initNewGame();
            currentState = STATE_PLAYING;
        } else if (key == '2' || key == 13 || key == KEY_ESC) {
            currentState = STATE_MENU;
        }
    }

    glutPostRedisplay();
}

void MouseClicked(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;

    // Convert mouse Y (top=0) to OpenGL Y (bottom=0)
    int gy = WIN_HEIGHT - y;

    if (currentState == STATE_MENU) {
        if (x >= 310 && x <= 710) {
            if (gy >= 490 && gy <= 560) {
                currentState = STATE_TAXI_SELECT;
            } else if (gy >= 390 && gy <= 460) {
                loadLeaderboard(topScores, topNames, &leaderboardCount);
                currentState = STATE_LEADERBOARD;
            } else if (gy >= 290 && gy <= 360) {
                cleanupMemory();
                exit(0);
            }
        }
    } else if (currentState == STATE_LEADERBOARD) {
        if (x >= 360 && x <= 660 && gy >= 160 && gy <= 220) {
            currentState = STATE_MENU;
        }
    } else if (currentState == STATE_TAXI_SELECT) {
        if (x >= 240 && x <= 780) {
            if (gy >= 500 && gy <= 580) {
                playerTaxiColor = TAXI_YELLOW;
                playerName = "";
                currentState = STATE_NAME_INPUT;
            } else if (gy >= 390 && gy <= 470) {
                playerTaxiColor = TAXI_RED;
                playerName = "";
                currentState = STATE_NAME_INPUT;
            } else if (gy >= 280 && gy <= 360) {
                playerTaxiColor = (rand() % 2 == 0) ? TAXI_YELLOW : TAXI_RED;
                playerName = "";
                currentState = STATE_NAME_INPUT;
            }
        }
    } else if (currentState == STATE_NAME_INPUT) {
        if (x >= 360 && x <= 660 && gy >= 280 && gy <= 345) {
            if (playerName.empty()) playerName = "Driver";
            initNewGame();
            currentState = STATE_PLAYING;
        }
    } else if (currentState == STATE_GAME_OVER) {
        if (x >= 310 && x <= 710) {
            if (gy >= 285 && gy <= 350) {
                loadLeaderboard(topScores, topNames, &leaderboardCount);
                currentState = STATE_LEADERBOARD;
            } else if (gy >= 195 && gy <= 260) {
                currentState = STATE_MENU;
            }
        }
    }

    glutPostRedisplay();
}

void Timer(int unused) {
    if (currentState == STATE_PLAYING && !isPaused) {
        int now = glutGet(GLUT_ELAPSED_TIME);
        remainingMs = GAME_DURATION_MS - (now - gameStartMs);

        if (remainingMs <= 0) {
            remainingMs = 0;
            if (!leaderboardUpdated) {
                loadLeaderboard(topScores, topNames, &leaderboardCount);
                updateLeaderboard(score, playerName);
                leaderboardUpdated = true;
            }
            currentState = STATE_GAME_OVER;
        } else {
            moveTrafficCars(now);

            if (autoMode) {
                stepAutoMode(now);
            } else {
                if (keyHeld[0])      attemptPlayerMove(0, -1, 3);
                else if (keyHeld[1]) attemptPlayerMove(0, 1, 1);
                else if (keyHeld[2]) attemptPlayerMove(-1, 0, 0);
                else if (keyHeld[3]) attemptPlayerMove(1, 0, 2);
            }
        }
    }

    glutTimerFunc(25, Timer, 0);
    glutPostRedisplay();
}

// ============================================================
//  MAIN
// ============================================================
int main(int argc, char* argv[]) {
    InitRandomizer();
    allocateBaseMemory();
    loadLeaderboard(topScores, topNames, &leaderboardCount);

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 30);
    glutInitWindowSize(WIN_WIDTH, WIN_HEIGHT);
    glutCreateWindow("Rush Hour - Department of Computing");
    SetCanvasSize(WIN_WIDTH, WIN_HEIGHT);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutSpecialUpFunc(NonPrintableKeysUp);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutTimerFunc(25, Timer, 0);

    glutMainLoop();
    cleanupMemory();
    return 0;
}
