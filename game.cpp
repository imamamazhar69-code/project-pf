// ============================================================
//  Names:       Imama Mazhar, Hania Khalid
//  Roll Nos:    260201047, 260201077
//  Section:     B
//
//  File:        game.cpp  -  Rush Hour Game (1st Semester PF)
//
//  Concepts Used:
//    1. Basic C++ (variables, loops, if/else, arrays, strings)
//    2. Functions
//    3. Pointers
//    4. Dynamic Memory Allocation (new[] and delete[])
//    5. File Handling (highscores.txt leaderboard)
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
//  CONSTANTS (No enums, structs, or classes used)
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
const int START_PASSENGERS = 4;

// Cell types for the 20x20 board
const int CELL_ROAD     = 0;
const int CELL_BUILDING = 1;
const int CELL_TREE     = 2;
const int CELL_BOX      = 3;

// Game screen states
const int STATE_MENU        = 0;
const int STATE_LEADERBOARD = 1;
const int STATE_TAXI_SELECT = 2;
const int STATE_NAME_INPUT  = 3;
const int STATE_PLAYING     = 4;
const int STATE_GAME_OVER   = 5;

// Taxi colors
const int TAXI_YELLOW = 0;
const int TAXI_RED    = 1;

// Direction codes: 0=up, 1=right, 2=down, 3=left
const int DIR_UP    = 0;
const int DIR_RIGHT = 1;
const int DIR_DOWN  = 2;
const int DIR_LEFT  = 3;

// Other cars color palette (no RED, no YELLOW, no ORANGE)
const int CAR_PALETTE_SIZE = 6;
int carPalette[CAR_PALETTE_SIZE] = {
    BLUE, LIME_GREEN, DEEP_SKY_BLUE, PURPLE, TEAL, STEEL_BLUE
};

// ============================================================
//  DYNAMICALLY ALLOCATED ARRAYS (Pointers + new[] / delete[])
// ============================================================
// 20x20 board stored as a 1D dynamic array: index = row * BOARD_SIZE + col
int* board = NULL;

// Parallel dynamic arrays for waiting passengers (size MAX_PASSENGERS)
int*  passengerRows   = NULL;
int*  passengerCols   = NULL;
bool* passengerActive = NULL;

// Parallel dynamic arrays for other moving cars (grown dynamically as needed)
int* otherCarRows         = NULL;
int* otherCarCols         = NULL;
int* otherCarDirs         = NULL;
int* otherCarColors       = NULL;
int* otherCarLastOvertake = NULL;
int  numOtherCars         = 0;
int  otherCarCapacity     = 0;

// Parallel dynamic arrays for top 5 leaderboard
int*    topScores        = NULL;
string* topNames         = NULL;
int     leaderboardCount = 0;

// Random main road positions (guarantee all 4 corners stay connected without BFS)
int streetRow1 = 6;
int streetRow2 = 13;
int avenueCol1 = 6;
int avenueCol2 = 13;

// Previous position remembered in simple AUTO mode to avoid bouncing back
int prevAutoRow = -1;
int prevAutoCol = -1;

// ============================================================
//  GAME STATE VARIABLES
// ============================================================
int    currentState    = STATE_MENU;
int    playerTaxiColor = TAXI_YELLOW;
string playerName      = "";
string statusMessage   = "Pick up a passenger with SPACE!";
int    statusMsgEndMs  = 0;

// Player taxi state
int  taxiRow           = 0;
int  taxiCol           = 0;
int  taxiDir           = DIR_RIGHT;
int  score             = 0;
int  passengersDropped = 0;
bool hasPassenger      = false;
int  destRow           = -1;
int  destCol           = -1;

// Movement and timing
bool autoMode           = false;
bool isPaused           = false;
int  pauseStartMs       = 0;
bool keyHeld[4]         = { false, false, false, false }; // left, right, up, down
int  gameStartMs        = 0;
int  remainingMs        = GAME_DURATION_MS;
int  lastTaxiMoveMs     = 0;
int  lastCarMoveMs      = 0;
int  lastHitPenaltyMs   = 0;
int  carMoveIntervalMs  = 420;
bool leaderboardUpdated = false;

// ============================================================
//  FUNCTION DECLARATIONS
// ============================================================
void AllocateMemory();
void FreeMemory();
void GrowOtherCarArrays();

int  getCell(int r, int c);
void setCell(int r, int c, int value);
bool isInsideBoard(int r, int c);
bool isRoadOnly(int r, int c);
void cellToPixel(int row, int col, int* px, int* py);

void   removeLastChar(string* text);
string shortenText(string text, int maxLen);
string cleanLoadedName(string text);
void   setStatusMessage(string msg, int durationMs);
void   drawText(float x, float y, string text, float* color, int fontSize);

void loadLeaderboard(int* scores, string* names, int* count);
void saveLeaderboard(int* scores, string* names, int count);
void updateLeaderboard(int newScore, string name);

bool isProtectedCornerCell(int r, int c);
bool isMainRoad(int r, int c);
int  countOpenRoadNeighbors(int r, int c);
void placeObstacles();
void generateBoard();
bool isCellOccupiedByCar(int r, int c);
bool isCellOccupiedByPassenger(int r, int c);
void spawnPassenger(int slot);
int  countWaitingPassengers();
void addOtherCar();
void initNewGame();

bool findNearestPassengerTarget(int* outRow, int* outCol);
void stepAutoMode();

void checkOvertakeBonus(int nowMs);
void attemptPlayerMove(int dRow, int dCol, int dirCode);
void generateDestination(int pickupR, int pickupC);
void handlePickupOrDropoff();
void moveOtherCars(int nowMs);

void drawTree(int px, int py);
void drawBox(int px, int py);
void drawStickPassenger(int px, int py);
void drawCarSprite(int px, int py, float* bodyColor, bool isTaxi, int dirCode);
void drawBoard();
void drawHUD();
void drawMenuButton(int x, int y, int w, int h, string label, float* bg, float* fg);
void drawStartMenu();
void drawLeaderboardScreen();
void drawTaxiSelectScreen();
void drawNameInputScreen();
void drawGameOverScreen();

// ============================================================
//  MEMORY MANAGEMENT (Dynamic Memory Allocation + Pointers)
// ============================================================
void AllocateMemory() {
    if (board == NULL) {
        board = new int[BOARD_SIZE * BOARD_SIZE];
    }

    if (passengerRows == NULL) {
        passengerRows   = new int[MAX_PASSENGERS];
        passengerCols   = new int[MAX_PASSENGERS];
        passengerActive = new bool[MAX_PASSENGERS];
    }

    if (topScores == NULL) {
        topScores = new int[MAX_LEADERBOARD];
        topNames  = new string[MAX_LEADERBOARD];
    }

    if (otherCarRows == NULL) {
        otherCarCapacity     = 8;
        otherCarRows         = new int[otherCarCapacity];
        otherCarCols         = new int[otherCarCapacity];
        otherCarDirs         = new int[otherCarCapacity];
        otherCarColors       = new int[otherCarCapacity];
        otherCarLastOvertake = new int[otherCarCapacity];
    }
}

void FreeMemory() {
    delete[] board;
    board = NULL;

    delete[] passengerRows;
    passengerRows = NULL;
    delete[] passengerCols;
    passengerCols = NULL;
    delete[] passengerActive;
    passengerActive = NULL;

    delete[] otherCarRows;
    otherCarRows = NULL;
    delete[] otherCarCols;
    otherCarCols = NULL;
    delete[] otherCarDirs;
    otherCarDirs = NULL;
    delete[] otherCarColors;
    otherCarColors = NULL;
    delete[] otherCarLastOvertake;
    otherCarLastOvertake = NULL;
    otherCarCapacity = 0;

    delete[] topScores;
    topScores = NULL;
    delete[] topNames;
    topNames = NULL;
}

void GrowOtherCarArrays() {
    int newCap = otherCarCapacity * 2;
    if (newCap < 8) {
        newCap = 8;
    }

    int* newRows         = new int[newCap];
    int* newCols         = new int[newCap];
    int* newDirs         = new int[newCap];
    int* newColors       = new int[newCap];
    int* newLastOvertake = new int[newCap];

    for (int i = 0; i < numOtherCars; i++) {
        newRows[i]         = otherCarRows[i];
        newCols[i]         = otherCarCols[i];
        newDirs[i]         = otherCarDirs[i];
        newColors[i]       = otherCarColors[i];
        newLastOvertake[i] = otherCarLastOvertake[i];
    }

    delete[] otherCarRows;
    delete[] otherCarCols;
    delete[] otherCarDirs;
    delete[] otherCarColors;
    delete[] otherCarLastOvertake;

    otherCarRows         = newRows;
    otherCarCols         = newCols;
    otherCarDirs         = newDirs;
    otherCarColors       = newColors;
    otherCarLastOvertake = newLastOvertake;
    otherCarCapacity     = newCap;
}

// ============================================================
//  CANVAS, COORDINATE & STRING HELPERS
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int getCell(int r, int c) {
    return board[r * BOARD_SIZE + c];
}

void setCell(int r, int c, int value) {
    board[r * BOARD_SIZE + c] = value;
}

bool isInsideBoard(int r, int c) {
    if (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE) {
        return true;
    }
    return false;
}

bool isRoadOnly(int r, int c) {
    if (isInsideBoard(r, c) && getCell(r, c) == CELL_ROAD) {
        return true;
    }
    return false;
}

// Convert grid (row, col) where row 0 is TOP to OpenGL bottom-left pixel (x, y)
void cellToPixel(int row, int col, int* px, int* py) {
    *px = BOARD_X + col * CELL_SIZE;
    *py = BOARD_Y + (BOARD_SIZE - 1 - row) * CELL_SIZE;
}

void removeLastChar(string* text) {
    int len = text->length();
    if (len <= 0) {
        return;
    }
    string updated = "";
    for (int i = 0; i < len - 1; i++) {
        updated = updated + (*text)[i];
    }
    *text = updated;
}

string shortenText(string text, int maxLen) {
    int len = text.length();
    if (len <= maxLen) {
        return text;
    }
    string shortText = "";
    for (int i = 0; i < maxLen; i++) {
        shortText = shortText + text[i];
    }
    return shortText;
}

string cleanLoadedName(string text) {
    int start = 0;
    int end = text.length() - 1;

    while (start <= end && (text[start] == ' ' || text[start] == '\t')) {
        start++;
    }
    while (end >= start && (text[end] == '\r' || text[end] == '\n' || text[end] == ' ' || text[end] == '\t')) {
        end--;
    }

    string cleaned = "";
    for (int i = start; i <= end; i++) {
        cleaned = cleaned + text[i];
    }
    return cleaned;
}

void setStatusMessage(string msg, int durationMs) {
    statusMessage = msg;
    statusMsgEndMs = glutGet(GLUT_ELAPSED_TIME) + durationMs;
}

void drawText(float x, float y, string text, float* color, int fontSize) {
    if (color != NULL) {
        glColor3fv(color);
    }
    glRasterPos2f(x, y);

    int len = text.length();
    for (int i = 0; i < len; i++) {
        if (fontSize == 24) {
            glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, text[i]);
        } else if (fontSize == 18) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, text[i]);
        } else {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, text[i]);
        }
    }
}

// ============================================================
//  FILE HANDLING: LEADERBOARD (highscores.txt)
// ============================================================
void loadLeaderboard(int* scores, string* names, int* count) {
    *count = 0;
    for (int i = 0; i < MAX_LEADERBOARD; i++) {
        scores[i] = 0;
        names[i]  = "";
    }

    ifstream inFile("highscores.txt");
    if (!inFile.is_open()) {
        return; // first time playing: empty leaderboard
    }

    int loadedScore = 0;
    string rawName = "";

    while (*count < MAX_LEADERBOARD && (inFile >> loadedScore)) {
        getline(inFile, rawName);
        string cleaned = cleanLoadedName(rawName);
        if (cleaned.length() > 0) {
            scores[*count] = loadedScore;
            names[*count]  = cleaned;
            *count = *count + 1;
        }
    }

    inFile.close();
}

void saveLeaderboard(int* scores, string* names, int count) {
    ofstream outFile("highscores.txt");
    if (!outFile.is_open()) {
        return;
    }

    for (int i = 0; i < count; i++) {
        outFile << scores[i] << " " << names[i] << "\n";
    }

    outFile.close();
}

void updateLeaderboard(int newScore, string name) {
    string cleanName = name;
    if (cleanName.length() == 0) {
        cleanName = "Driver";
    }

    if (leaderboardCount < MAX_LEADERBOARD) {
        topScores[leaderboardCount] = newScore;
        topNames[leaderboardCount]  = cleanName;
        leaderboardCount++;
    } else if (newScore > topScores[MAX_LEADERBOARD - 1]) {
        // Remove lowest score (last element after descending sort)
        topScores[MAX_LEADERBOARD - 1] = newScore;
        topNames[MAX_LEADERBOARD - 1]  = cleanName;
    } else {
        return;
    }

    // Sort descending by score (simple swap sort)
    for (int i = 0; i < leaderboardCount - 1; i++) {
        for (int j = i + 1; j < leaderboardCount; j++) {
            if (topScores[j] > topScores[i]) {
                int tempScore = topScores[i];
                topScores[i]  = topScores[j];
                topScores[j]  = tempScore;

                string tempName = topNames[i];
                topNames[i]     = topNames[j];
                topNames[j]     = tempName;
            }
        }
    }

    saveLeaderboard(topScores, topNames, leaderboardCount);
}

// ============================================================
//  BOARD GENERATION & ENTITY PLACEMENT
// ============================================================
bool isProtectedCornerCell(int r, int c) {
    if (r == 0 && c == 0) return true;
    if (r == 0 && c == 1) return true;
    if (r == 1 && c == 0) return true;
    if (r == 0 && c == BOARD_SIZE - 1) return true;
    if (r == BOARD_SIZE - 1 && c == 0) return true;
    if (r == BOARD_SIZE - 1 && c == BOARD_SIZE - 1) return true;
    return false;
}

// Main border roads + 2 random cross-streets + 2 random avenues guarantee
// every corner and block is reachable using simple grid rules (no BFS)
bool isMainRoad(int r, int c) {
    if (r == 0 || r == BOARD_SIZE - 1) return true;
    if (c == 0 || c == BOARD_SIZE - 1) return true;
    if (r == streetRow1 || r == streetRow2) return true;
    if (c == avenueCol1 || c == avenueCol2) return true;
    return false;
}

int countOpenRoadNeighbors(int r, int c) {
    int count = 0;
    if (isRoadOnly(r - 1, c)) count++;
    if (isRoadOnly(r + 1, c)) count++;
    if (isRoadOnly(r, c - 1)) count++;
    if (isRoadOnly(r, c + 1)) count++;
    return count;
}

void placeObstacles() {
    int placedTrees = 0;
    int placedBoxes = 0;
    int guard = 0;

    // Place trees and boxes inside block roads so main roads and corners stay open
    while ((placedTrees < NUM_TREES || placedBoxes < NUM_BOXES) && guard < 3000) {
        guard++;
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (isProtectedCornerCell(r, c) || isMainRoad(r, c) || getCell(r, c) != CELL_ROAD) {
            continue;
        }
        if (countOpenRoadNeighbors(r, c) < 2) {
            continue;
        }

        int type = CELL_BOX;
        if (placedTrees < NUM_TREES) {
            type = CELL_TREE;
        }

        setCell(r, c, type);
        if (type == CELL_TREE) {
            placedTrees++;
        } else {
            placedBoxes++;
        }
    }
}

void generateBoard() {
    // Pick random inner streets and avenues for a fresh connected city every game
    streetRow1 = 4 + (rand() % 5);   // row 4..8
    streetRow2 = 11 + (rand() % 5);  // row 11..15
    avenueCol1 = 4 + (rand() % 5);   // col 4..8
    avenueCol2 = 11 + (rand() % 5);  // col 11..15

    // Start with all roads (white)
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            setCell(r, c, CELL_ROAD);
        }
    }

    int buildingsPlaced = 0;
    int attempts = 0;

    // Place small building strips inside the city blocks (35% = 140 cells)
    while (buildingsPlaced < TARGET_BUILDINGS && attempts < 8000) {
        attempts++;
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        int len = 1 + (rand() % 4);
        int horiz = rand() % 2;

        for (int k = 0; k < len && buildingsPlaced < TARGET_BUILDINGS; k++) {
            int cr = r;
            int cc = c;
            if (horiz == 1) {
                cc = c + k;
            } else {
                cr = r + k;
            }

            if (!isInsideBoard(cr, cc) || isProtectedCornerCell(cr, cc) || isMainRoad(cr, cc)) {
                break;
            }
            if (getCell(cr, cc) != CELL_ROAD) {
                break;
            }

            setCell(cr, cc, CELL_BUILDING);
            buildingsPlaced++;
        }
    }

    // Fill any remaining cells one-by-one to reach exact 140 buildings
    while (buildingsPlaced < TARGET_BUILDINGS) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (isProtectedCornerCell(r, c) || isMainRoad(r, c) || getCell(r, c) != CELL_ROAD) {
            continue;
        }
        setCell(r, c, CELL_BUILDING);
        buildingsPlaced++;
    }

    placeObstacles();
}

bool isCellOccupiedByCar(int r, int c) {
    if (r == taxiRow && c == taxiCol) {
        return true;
    }
    for (int i = 0; i < numOtherCars; i++) {
        if (otherCarRows[i] == r && otherCarCols[i] == c) {
            return true;
        }
    }
    return false;
}

bool isCellOccupiedByPassenger(int r, int c) {
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (passengerActive[i] && passengerRows[i] == r && passengerCols[i] == c) {
            return true;
        }
    }
    return false;
}

void spawnPassenger(int slot) {
    if (slot < 0 || slot >= MAX_PASSENGERS) {
        return;
    }

    for (int tries = 0; tries < 1000; tries++) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (getCell(r, c) != CELL_ROAD) continue;
        if (isCellOccupiedByCar(r, c)) continue;
        if (isCellOccupiedByPassenger(r, c)) continue;
        if (hasPassenger && r == destRow && c == destCol) continue;

        passengerRows[slot]   = r;
        passengerCols[slot]   = c;
        passengerActive[slot] = true;
        return;
    }
}

int countWaitingPassengers() {
    int count = 0;
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (passengerActive[i]) {
            count++;
        }
    }
    return count;
}

void addOtherCar() {
    if (numOtherCars >= otherCarCapacity) {
        GrowOtherCarArrays();
    }

    for (int tries = 0; tries < 1000; tries++) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (getCell(r, c) != CELL_ROAD) continue;
        if (r <= 1 && c <= 1) continue; // keep start corner clear
        if (isCellOccupiedByCar(r, c)) continue;
        if (isCellOccupiedByPassenger(r, c)) continue;

        otherCarRows[numOtherCars]         = r;
        otherCarCols[numOtherCars]         = c;
        otherCarDirs[numOtherCars]         = rand() % 4;
        otherCarColors[numOtherCars]       = carPalette[numOtherCars % CAR_PALETTE_SIZE];
        otherCarLastOvertake[numOtherCars] = -5000;
        numOtherCars++;
        return;
    }
}

void initNewGame() {
    generateBoard();

    // Player taxi always starts at top-left corner (0, 0)
    taxiRow           = 0;
    taxiCol           = 0;
    taxiDir           = DIR_RIGHT;
    score             = 0;
    passengersDropped = 0;
    hasPassenger      = false;
    destRow           = -1;
    destCol           = -1;
    autoMode          = false;
    isPaused          = false;
    pauseStartMs      = 0;
    prevAutoRow       = -1;
    prevAutoCol       = -1;

    for (int i = 0; i < 4; i++) {
        keyHeld[i] = false;
    }

    numOtherCars      = 0;
    carMoveIntervalMs = 420;
    for (int i = 0; i < INITIAL_CARS; i++) {
        addOtherCar();
    }

    for (int i = 0; i < MAX_PASSENGERS; i++) {
        passengerActive[i] = false;
    }
    for (int i = 0; i < START_PASSENGERS; i++) {
        spawnPassenger(i);
    }

    int now = glutGet(GLUT_ELAPSED_TIME);
    gameStartMs        = now;
    remainingMs        = GAME_DURATION_MS;
    lastTaxiMoveMs     = now;
    lastCarMoveMs      = now;
    lastHitPenaltyMs   = now - 2000;
    leaderboardUpdated = false;

    setStatusMessage("Go! Pick up with SPACE.", 3500);
}

// ============================================================
//  SIMPLE AUTO MODE TARGET HELPER (No BFS)
// ============================================================
bool findNearestPassengerTarget(int* outRow, int* outCol) {
    int bestDist = 999999;
    bool found = false;
    int dr[4] = { -1, 0, 1, 0 };
    int dc[4] = { 0, 1, 0, -1 };

    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (!passengerActive[i]) continue;

        for (int d = 0; d < 4; d++) {
            int ar = passengerRows[i] + dr[d];
            int ac = passengerCols[i] + dc[d];
            if (!isRoadOnly(ar, ac) || isCellOccupiedByPassenger(ar, ac)) continue;

            int dist = abs(ar - taxiRow) + abs(ac - taxiCol);
            if (dist < bestDist) {
                bestDist = dist;
                *outRow = ar;
                *outCol = ac;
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
    for (int i = 0; i < numOtherCars; i++) {
        int dist = abs(taxiRow - otherCarRows[i]) + abs(taxiCol - otherCarCols[i]);
        if (dist == 1 && (nowMs - otherCarLastOvertake[i]) > 1500) {
            otherCarLastOvertake[i] = nowMs;
            score = score + 1;
            setStatusMessage("Overtake! +1 point", 1400);
        }
    }
}

void attemptPlayerMove(int dRow, int dCol, int dirCode) {
    if (currentState != STATE_PLAYING) return;

    int now = glutGet(GLUT_ELAPSED_TIME);
    int moveInterval = 145; // Red taxi speed (slower)
    if (playerTaxiColor == TAXI_YELLOW) {
        moveInterval = 75;  // Yellow taxi speed (faster)
    }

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

    int cell = getCell(nr, nc);
    if (cell == CELL_BUILDING) {
        lastTaxiMoveMs = now;
        return;
    }

    // Hit obstacle (tree or box)
    if (cell == CELL_TREE || cell == CELL_BOX) {
        if (now - lastHitPenaltyMs > 350) {
            int penalty = 2; // Red taxi
            if (playerTaxiColor == TAXI_YELLOW) {
                penalty = 4; // Yellow taxi
            }
            score = score - penalty;
            lastHitPenaltyMs = now;
            setStatusMessage("Hit obstacle! -" + Num2Str(penalty) + " pts", 1500);
        }
        lastTaxiMoveMs = now;
        return;
    }

    // Hit a waiting person
    if (isCellOccupiedByPassenger(nr, nc)) {
        if (now - lastHitPenaltyMs > 350) {
            score = score - 5;
            lastHitPenaltyMs = now;
            setStatusMessage("Hit a person! -5 pts", 1500);
        }
        lastTaxiMoveMs = now;
        return;
    }

    // Hit another car
    for (int i = 0; i < numOtherCars; i++) {
        if (otherCarRows[i] == nr && otherCarCols[i] == nc) {
            if (now - lastHitPenaltyMs > 350) {
                int penalty = 3; // Red taxi
                if (playerTaxiColor == TAXI_YELLOW) {
                    penalty = 2; // Yellow taxi
                }
                score = score - penalty;
                otherCarLastOvertake[i] = now;
                lastHitPenaltyMs = now;
                setStatusMessage("Hit a car! -" + Num2Str(penalty) + " pts", 1500);
            }
            lastTaxiMoveMs = now;
            return;
        }
    }

    // Valid move on road
    taxiRow = nr;
    taxiCol = nc;
    lastTaxiMoveMs = now;
    checkOvertakeBonus(now);
}

void generateDestination(int pickupR, int pickupC) {
    for (int tries = 0; tries < 2000; tries++) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (getCell(r, c) != CELL_ROAD) continue;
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
        // Check if taxi is next to a waiting passenger
        for (int i = 0; i < MAX_PASSENGERS; i++) {
            if (!passengerActive[i]) continue;
            int dist = abs(passengerRows[i] - taxiRow) + abs(passengerCols[i] - taxiCol);
            if (dist <= 1) {
                int pR = passengerRows[i];
                int pC = passengerCols[i];
                passengerActive[i] = false;
                hasPassenger = true;
                generateDestination(pR, pC);

                // Always keep at least 3 waiting passengers on board
                if (countWaitingPassengers() < MIN_PASSENGERS) {
                    spawnPassenger(i);
                }

                setStatusMessage("Picked up! Go to GREEN.", 3000);
                return;
            }
        }
        setStatusMessage("Go next to a passenger!", 1500);
    } else {
        // Passenger can only be dropped at the exact GREEN destination
        if (taxiRow == destRow && taxiCol == destCol) {
            hasPassenger = false;
            destRow = -1;
            destCol = -1;
            score = score + 10;
            passengersDropped++;

            // Keep 3 to 5 passengers waiting on board
            for (int i = 0; i < MAX_PASSENGERS && countWaitingPassengers() < START_PASSENGERS; i++) {
                if (!passengerActive[i]) {
                    spawnPassenger(i);
                }
            }

            // Every 2 drop-offs: add 1 car & increase traffic speed
            if (passengersDropped % 2 == 0) {
                addOtherCar();
                carMoveIntervalMs = carMoveIntervalMs - 45;
                if (carMoveIntervalMs < 140) {
                    carMoveIntervalMs = 140;
                }
                setStatusMessage("+10 pts! +1 Car, Faster!", 3000);
            } else {
                setStatusMessage("Dropped off! +10 pts", 2500);
            }
        } else {
            setStatusMessage("Drop only at GREEN cell!", 1800);
        }
    }
}

void moveOtherCars(int nowMs) {
    if (nowMs - lastCarMoveMs < carMoveIntervalMs) return;
    lastCarMoveMs = nowMs;

    int dr[4] = { -1, 0, 1, 0 };
    int dc[4] = { 0, 1, 0, -1 };

    for (int i = 0; i < numOtherCars; i++) {
        // Try going straight first, then left/right turns, then reverse
        int candidates[4];
        candidates[0] = otherCarDirs[i];
        candidates[1] = (otherCarDirs[i] + 1) % 4;
        candidates[2] = (otherCarDirs[i] + 3) % 4;
        candidates[3] = (otherCarDirs[i] + 2) % 4;

        // Randomly swap turn order
        if (rand() % 2 == 0) {
            int temp = candidates[1];
            candidates[1] = candidates[2];
            candidates[2] = temp;
        }

        // Occasionally turn at intersections
        if (rand() % 5 == 0) {
            int temp = candidates[0];
            candidates[0] = candidates[1];
            candidates[1] = temp;
        }

        for (int k = 0; k < 4; k++) {
            int d = candidates[k];
            int nr = otherCarRows[i] + dr[d];
            int nc = otherCarCols[i] + dc[d];

            if (!isRoadOnly(nr, nc)) continue;
            if (isCellOccupiedByPassenger(nr, nc)) continue;

            // Avoid overlapping another traffic car
            bool hitOther = false;
            for (int j = 0; j < numOtherCars; j++) {
                if (j != i && otherCarRows[j] == nr && otherCarCols[j] == nc) {
                    hitOther = true;
                    break;
                }
            }
            if (hitOther) continue;

            // Avoid stopping on player taxi; apply collision penalty and try another lane
            if (nr == taxiRow && nc == taxiCol) {
                if (nowMs - lastHitPenaltyMs > 500) {
                    int penalty = 3;
                    if (playerTaxiColor == TAXI_YELLOW) {
                        penalty = 2;
                    }
                    score = score - penalty;
                    otherCarLastOvertake[i] = nowMs;
                    lastHitPenaltyMs = nowMs;
                    setStatusMessage("Car hit you! -" + Num2Str(penalty) + " pts", 1500);
                }
                continue;
            }

            otherCarRows[i] = nr;
            otherCarCols[i] = nc;
            otherCarDirs[i] = d;
            break;
        }
    }
}

void stepAutoMode() {
    if (!autoMode || currentState != STATE_PLAYING) return;

    int targetR = -1;
    int targetC = -1;

    if (hasPassenger) {
        if (taxiRow == destRow && taxiCol == destCol) {
            handlePickupOrDropoff();
            prevAutoRow = -1;
            prevAutoCol = -1;
            return;
        }
        targetR = destRow;
        targetC = destCol;
    } else {
        for (int i = 0; i < MAX_PASSENGERS; i++) {
            if (passengerActive[i]) {
                int dist = abs(passengerRows[i] - taxiRow) + abs(passengerCols[i] - taxiCol);
                if (dist <= 1) {
                    handlePickupOrDropoff();
                    prevAutoRow = -1;
                    prevAutoCol = -1;
                    return;
                }
            }
        }
        if (!findNearestPassengerTarget(&targetR, &targetC)) {
            return;
        }
    }

    // Simple PF steering: check the 4 neighbor cells and pick the valid one
    // closest to the target using row/column distance (no BFS)
    int dr[4] = { -1, 0, 1, 0 };
    int dc[4] = { 0, 1, 0, -1 };
    int dirs[4] = { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT };

    int bestDist = 999999;
    int bestIndex = -1;

    // First try valid moves without stepping straight back to the previous cell
    for (int d = 0; d < 4; d++) {
        int nr = taxiRow + dr[d];
        int nc = taxiCol + dc[d];

        if (!isRoadOnly(nr, nc)) continue;
        if (isCellOccupiedByPassenger(nr, nc)) continue;
        if (nr == prevAutoRow && nc == prevAutoCol) continue;

        bool carHere = false;
        for (int i = 0; i < numOtherCars; i++) {
            if (otherCarRows[i] == nr && otherCarCols[i] == nc) {
                carHere = true;
                break;
            }
        }
        if (carHere) continue;

        int dist = abs(nr - targetR) + abs(nc - targetC);
        if (dist < bestDist) {
            bestDist = dist;
            bestIndex = d;
        }
    }

    // If blocked at a dead end, allow turning back to the previous cell
    if (bestIndex == -1) {
        for (int d = 0; d < 4; d++) {
            int nr = taxiRow + dr[d];
            int nc = taxiCol + dc[d];

            if (!isRoadOnly(nr, nc)) continue;
            if (isCellOccupiedByPassenger(nr, nc)) continue;

            bool carHere = false;
            for (int i = 0; i < numOtherCars; i++) {
                if (otherCarRows[i] == nr && otherCarCols[i] == nc) {
                    carHere = true;
                    break;
                }
            }
            if (carHere) continue;

            int dist = abs(nr - targetR) + abs(nc - targetC);
            if (dist < bestDist) {
                bestDist = dist;
                bestIndex = d;
            }
        }
    }

    if (bestIndex != -1) {
        int oldRow = taxiRow;
        int oldCol = taxiCol;
        attemptPlayerMove(dr[bestIndex], dc[bestIndex], dirs[bestIndex]);
        if (taxiRow != oldRow || taxiCol != oldCol) {
            prevAutoRow = oldRow;
            prevAutoCol = oldCol;
        }
    }
}

// ============================================================
//  RENDERING FUNCTIONS
// ============================================================
void drawTree(int px, int py) {
    int cx = px + CELL_SIZE / 2;
    DrawRectangle(cx - 3, py + 4, 6, 12, colors[SADDLE_BROWN]);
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
    DrawCircle(cx, py + 29, 4.5f, colors[BLACK]);
    DrawLine(cx, py + 25, cx, py + 13, 2, colors[BLACK]);
    DrawLine(cx - 7, py + 21, cx + 7, py + 21, 2, colors[BLACK]);
    DrawLine(cx, py + 13, cx - 6, py + 5, 2, colors[BLACK]);
    DrawLine(cx, py + 13, cx + 6, py + 5, 2, colors[BLACK]);
}

void drawCarSprite(int px, int py, float* bodyColor, bool isTaxi, int dirCode) {
    // Roof / cabin
    DrawRoundRect(px + 9, py + 18, CELL_SIZE - 18, 10, bodyColor, 4.0f);
    // Main rectangle body
    DrawRoundRect(px + 5, py + 10, CELL_SIZE - 10, 13, bodyColor, 4.0f);
    // Windshield
    DrawRectangle(px + 12, py + 21, CELL_SIZE - 24, 5, colors[LIGHT_STEEL_BLUE]);

    if (isTaxi) {
        // Taxi roof sign
        DrawRectangle(px + CELL_SIZE / 2 - 4, py + 28, 8, 4, colors[WHITE]);
        DrawRectangle(px + CELL_SIZE / 2 - 2, py + 29, 4, 2, colors[BLACK]);

        // Small direction indicator headlight dot on the player's taxi
        if (dirCode == DIR_RIGHT) {
            DrawCircle(px + CELL_SIZE - 5, py + 16, 2.2f, colors[WHITE]);
        } else if (dirCode == DIR_LEFT) {
            DrawCircle(px + 5, py + 16, 2.2f, colors[WHITE]);
        } else if (dirCode == DIR_UP) {
            DrawCircle(px + CELL_SIZE / 2, py + 33, 2.0f, colors[WHITE]);
        } else {
            DrawCircle(px + CELL_SIZE / 2, py + 7, 2.0f, colors[WHITE]);
        }
    }

    // Two wheel circles
    DrawCircle(px + 11, py + 9, 4.5f, colors[BLACK]);
    DrawCircle(px + CELL_SIZE - 11, py + 9, 4.5f, colors[BLACK]);
    DrawCircle(px + 11, py + 9, 2.0f, colors[SILVER]);
    DrawCircle(px + CELL_SIZE - 11, py + 9, 2.0f, colors[SILVER]);
}

void drawBoard() {
    // Outer frame
    DrawRectangle(BOARD_X - 3, BOARD_Y - 3,
                  BOARD_SIZE * CELL_SIZE + 6, BOARD_SIZE * CELL_SIZE + 6,
                  colors[DARK_GRAY]);

    // Draw roads (white) and buildings (black)
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int px = 0;
            int py = 0;
            cellToPixel(r, c, &px, &py);

            if (getCell(r, c) == CELL_BUILDING) {
                DrawSquare(px, py, CELL_SIZE, colors[BLACK]);
                DrawRectangle(px + 4, py + 4, CELL_SIZE - 8, CELL_SIZE - 8, colors[DIM_GRAY]);
                DrawRectangle(px + 7, py + 7, CELL_SIZE - 14, CELL_SIZE - 14, colors[BLACK]);
            } else {
                DrawSquare(px, py, CELL_SIZE, colors[WHITE]);
            }
        }
    }

    // Highlight passenger destination in GREEN
    if (hasPassenger && isInsideBoard(destRow, destCol)) {
        int px = 0;
        int py = 0;
        cellToPixel(destRow, destCol, &px, &py);
        DrawSquare(px + 1, py + 1, CELL_SIZE - 2, colors[GREEN]);
        DrawSquare(px + 5, py + 5, CELL_SIZE - 10, colors[LIME_GREEN]);
        drawText(px + 2, py + 14, "DROP", colors[BLACK], 12);
    }

    // Draw crisp 20x20 grid lines
    for (int i = 0; i <= BOARD_SIZE; i++) {
        int x = BOARD_X + i * CELL_SIZE;
        DrawLine(x, BOARD_Y, x, BOARD_Y + BOARD_SIZE * CELL_SIZE, 1, colors[GRAY]);
        int y = BOARD_Y + i * CELL_SIZE;
        DrawLine(BOARD_X, y, BOARD_X + BOARD_SIZE * CELL_SIZE, y, 1, colors[GRAY]);
    }

    // Highlight AUTO mode target with a small cyan dot when active
    if (autoMode) {
        int autoTargetR = -1;
        int autoTargetC = -1;
        if (hasPassenger) {
            autoTargetR = destRow;
            autoTargetC = destCol;
        } else {
            findNearestPassengerTarget(&autoTargetR, &autoTargetC);
        }
        if (isInsideBoard(autoTargetR, autoTargetC)) {
            int px = 0;
            int py = 0;
            cellToPixel(autoTargetR, autoTargetC, &px, &py);
            DrawCircle(px + CELL_SIZE / 2, py + CELL_SIZE / 2, 5.0f, colors[DEEP_SKY_BLUE]);
        }
    }

    // Draw obstacles (trees and boxes)
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int px = 0;
            int py = 0;
            cellToPixel(r, c, &px, &py);
            int val = getCell(r, c);
            if (val == CELL_TREE) {
                drawTree(px, py);
            } else if (val == CELL_BOX) {
                drawBox(px, py);
            }
        }
    }

    // Draw waiting passengers (stick figures)
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (!passengerActive[i]) continue;
        int px = 0;
        int py = 0;
        cellToPixel(passengerRows[i], passengerCols[i], &px, &py);
        drawStickPassenger(px, py);
    }

    // Draw other moving cars (non-red, non-yellow)
    for (int i = 0; i < numOtherCars; i++) {
        int px = 0;
        int py = 0;
        cellToPixel(otherCarRows[i], otherCarCols[i], &px, &py);
        drawCarSprite(px, py, colors[otherCarColors[i]], false, otherCarDirs[i]);
    }

    // Draw player's taxi on top
    int tPx = 0;
    int tPy = 0;
    cellToPixel(taxiRow, taxiCol, &tPx, &tPy);
    float* taxiColor = colors[RED];
    if (playerTaxiColor == TAXI_YELLOW) {
        taxiColor = colors[GOLD];
    }
    drawCarSprite(tPx, tPy, taxiColor, true, taxiDir);
}

void drawHUD() {
    DrawRoundRect(HUD_X - 8, BOARD_Y, 212, BOARD_SIZE * CELL_SIZE, colors[DARK_SLATE_GRAY], 10.0f);

    drawText(HUD_X + 12, 765, "RUSH HOUR", colors[GOLD], 24);
    DrawLine(HUD_X, 750, HUD_X + 195, 750, 2, colors[SILVER]);

    string displayName = playerName;
    if (displayName.length() == 0) {
        displayName = "Driver";
    }
    displayName = shortenText(displayName, 14);
    drawText(HUD_X + 4, 720, "Driver: " + displayName, colors[WHITE], 18);

    if (playerTaxiColor == TAXI_YELLOW) {
        drawText(HUD_X + 4, 688, "Taxi: Yellow (Fast)", colors[YELLOW], 18);
    } else {
        drawText(HUD_X + 4, 688, "Taxi: Red (Slow)", colors[TOMATO], 18);
    }

    int secs = (remainingMs + 999) / 1000;
    if (secs < 0) secs = 0;
    int mins = secs / 60;
    int remS = secs % 60;
    string zeroPad = "";
    if (remS < 10) {
        zeroPad = "0";
    }
    string timeStr = Num2Str(mins) + ":" + zeroPad + Num2Str(remS);
    float* timeCol = colors[CYAN];
    if (secs <= 30) {
        timeCol = colors[TOMATO];
    }
    drawText(HUD_X + 4, 645, "Time: " + timeStr, timeCol, 24);

    float* scoreCol = colors[WHITE];
    if (score >= WIN_SCORE) {
        scoreCol = colors[LIME_GREEN];
    }
    drawText(HUD_X + 4, 608, "Score: " + Num2Str(score) + " / 100", scoreCol, 24);

    drawText(HUD_X + 4, 565, "Dropped: " + Num2Str(passengersDropped), colors[LIGHT_GRAY], 18);
    drawText(HUD_X + 4, 535, "Waiting: " + Num2Str(countWaitingPassengers()), colors[LIGHT_GRAY], 18);
    drawText(HUD_X + 4, 505, "Traffic Cars: " + Num2Str(numOtherCars), colors[LIGHT_GRAY], 18);

    if (hasPassenger) {
        drawText(HUD_X + 4, 468, "Passenger: ONBOARD", colors[LIME_GREEN], 18);
        drawText(HUD_X + 4, 442, "Go to GREEN cell!", colors[LIME_GREEN], 12);
    } else {
        drawText(HUD_X + 4, 468, "Passenger: NONE", colors[WHEAT], 18);
        drawText(HUD_X + 4, 442, "Find a stick figure", colors[WHEAT], 12);
    }

    if (autoMode) {
        drawText(HUD_X + 4, 405, "AUTO Mode: ON", colors[CYAN], 18);
    } else {
        drawText(HUD_X + 4, 405, "AUTO Mode: OFF", colors[SILVER], 18);
    }

    DrawLine(HUD_X, 385, HUD_X + 195, 385, 1, colors[GRAY]);
    drawText(HUD_X + 4, 355, "CONTROLS:", colors[GOLD], 18);
    drawText(HUD_X + 4, 332, "Arrows : Drive", colors[WHITE], 12);
    drawText(HUD_X + 4, 312, "SPACE  : Pickup/Drop", colors[WHITE], 12);
    drawText(HUD_X + 4, 292, "A      : Toggle AUTO", colors[WHITE], 12);
    drawText(HUD_X + 4, 272, "P      : Pause/Resume", colors[WHITE], 12);
    drawText(HUD_X + 4, 252, "M      : Main Menu", colors[WHITE], 12);
    drawText(HUD_X + 4, 232, "ESC    : Exit", colors[WHITE], 12);

    DrawLine(HUD_X, 210, HUD_X + 195, 210, 1, colors[GRAY]);
    drawText(HUD_X + 4, 185, "RULES:", colors[TOMATO], 12);
    drawText(HUD_X + 4, 165, "Drop: +10 | Overtake: +1", colors[LIGHT_GRAY], 12);
    drawText(HUD_X + 4, 145, "Hit Person: -5", colors[LIGHT_GRAY], 12);
    if (playerTaxiColor == TAXI_YELLOW) {
        drawText(HUD_X + 4, 125, "Tree/Box: -4 | Car: -2", colors[LIGHT_GRAY], 12);
    } else {
        drawText(HUD_X + 4, 125, "Tree/Box: -2 | Car: -3", colors[LIGHT_GRAY], 12);
    }

    int now = glutGet(GLUT_ELAPSED_TIME);
    if (now < statusMsgEndMs) {
        DrawRoundRect(HUD_X, 55, 196, 50, colors[MIDNIGHT_BLUE], 6.0f);
        drawText(HUD_X + 6, 75, shortenText(statusMessage, 28), colors[YELLOW], 12);
    }
}

void drawMenuButton(int x, int y, int w, int h, string label, float* bg, float* fg) {
    DrawRoundRect(x, y, w, h, bg, 10.0f);
    drawText(x + 24, y + h / 2 - 7, label, fg, 24);
}

void drawStartMenu() {
    DrawRoundRect(200, 120, 620, 620, colors[DARK_SLATE_GRAY], 18.0f);
    drawText(365, 670, "RUSH HOUR TAXI", colors[GOLD], 24);
    drawText(345, 630, "Programming Fundamentals Project", colors[LIGHT_GRAY], 18);

    drawMenuButton(310, 490, 400, 70, "1. Start New Game", colors[FOREST_GREEN], colors[WHITE]);
    drawMenuButton(310, 390, 400, 70, "2. View Leaderboard", colors[ROYAL_BLUE], colors[WHITE]);
    drawMenuButton(310, 290, 400, 70, "3. Exit Game", colors[FIREBRICK], colors[WHITE]);

    drawText(355, 205, "Click a button or press 1, 2, or 3", colors[WHEAT], 18);
    drawText(325, 165, "Goal: Score 100+ points within 3 minutes!", colors[CYAN], 18);
}

void drawLeaderboardScreen() {
    DrawRoundRect(200, 120, 620, 620, colors[DARK_SLATE_GRAY], 18.0f);
    drawText(370, 670, "TOP 5 LEADERBOARD", colors[GOLD], 24);
    DrawLine(250, 645, 770, 645, 2, colors[SILVER]);

    if (leaderboardCount == 0) {
        drawText(335, 450, "No high scores recorded yet!", colors[LIGHT_GRAY], 24);
    } else {
        for (int i = 0; i < leaderboardCount; i++) {
            int yPos = 570 - i * 65;
            DrawRoundRect(260, yPos - 15, 500, 48, colors[MIDNIGHT_BLUE], 8.0f);
            string rowText = Num2Str(i + 1) + ".  " + shortenText(topNames[i], 18);
            drawText(285, yPos + 3, rowText, colors[WHITE], 24);
            drawText(640, yPos + 3, Num2Str(topScores[i]) + " pts", colors[YELLOW], 24);
        }
    }

    drawMenuButton(360, 160, 300, 60, "Back to Menu (B / ESC)", colors[ROYAL_BLUE], colors[WHITE]);
}

void drawTaxiSelectScreen() {
    DrawRoundRect(180, 130, 660, 600, colors[DARK_SLATE_GRAY], 18.0f);
    drawText(365, 665, "CHOOSE YOUR TAXI", colors[GOLD], 24);

    drawMenuButton(240, 500, 540, 80, "1. Yellow Taxi  (Fast | Box -4, Car -2)", colors[DARK_GOLDEN_ROD], colors[WHITE]);
    drawMenuButton(240, 390, 540, 80, "2. Red Taxi     (Slow | Box -2, Car -3)", colors[FIREBRICK], colors[WHITE]);
    drawMenuButton(240, 280, 540, 80, "3. Random Taxi  (Assign Randomly)", colors[TEAL], colors[WHITE]);

    drawText(345, 205, "Click an option or press 1, 2, or 3", colors[WHEAT], 18);
    drawText(415, 165, "Press ESC to go back", colors[LIGHT_GRAY], 18);
}

void drawNameInputScreen() {
    DrawRoundRect(200, 180, 620, 480, colors[DARK_SLATE_GRAY], 18.0f);
    drawText(355, 590, "ENTER DRIVER NAME", colors[GOLD], 24);

    if (playerTaxiColor == TAXI_YELLOW) {
        drawText(380, 535, "Selected: YELLOW TAXI", colors[YELLOW], 18);
    } else {
        drawText(395, 535, "Selected: RED TAXI", colors[TOMATO], 18);
    }

    DrawRoundRect(270, 410, 480, 65, colors[WHITE], 8.0f);
    drawText(290, 434, playerName + "_", colors[BLACK], 24);

    drawMenuButton(360, 280, 300, 65, "Start Driving (ENTER)", colors[FOREST_GREEN], colors[WHITE]);
    drawText(330, 225, "Type your name and press ENTER to begin", colors[LIGHT_GRAY], 18);
}

void drawGameOverScreen() {
    DrawRoundRect(200, 130, 620, 580, colors[DARK_SLATE_GRAY], 18.0f);

    bool won = false;
    if (score >= WIN_SCORE) {
        won = true;
    }

    if (won) {
        drawText(425, 640, "YOU WIN!", colors[LIME_GREEN], 24);
    } else {
        drawText(415, 640, "TIME'S UP!", colors[TOMATO], 24);
    }

    string finalName = playerName;
    if (finalName.length() == 0) {
        finalName = "Driver";
    }

    drawText(340, 560, "Driver: " + finalName, colors[WHITE], 24);
    drawText(340, 510, "Final Score: " + Num2Str(score) + " points", colors[YELLOW], 24);
    drawText(340, 460, "Passengers Dropped: " + Num2Str(passengersDropped), colors[CYAN], 24);

    if (won) {
        drawText(340, 410, "Target of 100+ points achieved!", colors[LIME_GREEN], 18);
    } else {
        drawText(340, 410, "Needed 100 points to win.", colors[LIGHT_GRAY], 18);
    }

    drawMenuButton(310, 285, 400, 65, "1. View Leaderboard", colors[ROYAL_BLUE], colors[WHITE]);
    drawMenuButton(310, 195, 400, 65, "2. Back to Main Menu", colors[FOREST_GREEN], colors[WHITE]);
    drawText(365, 160, "Press R - Play Again", colors[WHEAT], 18);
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
        if (isPaused) {
            DrawRoundRect(215, 365, 390, 95, colors[MIDNIGHT_BLUE], 12.0f);
            drawText(345, 418, "PAUSED", colors[GOLD], 24);
            drawText(278, 385, "Press P to resume playing", colors[WHITE], 18);
        }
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
            attemptPlayerMove(0, -1, DIR_LEFT);
        } else if (key == GLUT_KEY_RIGHT) {
            keyHeld[1] = true;
            attemptPlayerMove(0, 1, DIR_RIGHT);
        } else if (key == GLUT_KEY_UP) {
            keyHeld[2] = true;
            attemptPlayerMove(-1, 0, DIR_UP);
        } else if (key == GLUT_KEY_DOWN) {
            keyHeld[3] = true;
            attemptPlayerMove(1, 0, DIR_DOWN);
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
            FreeMemory();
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
            if (rand() % 2 == 0) {
                playerTaxiColor = TAXI_YELLOW;
            } else {
                playerTaxiColor = TAXI_RED;
            }
            playerName = "";
            currentState = STATE_NAME_INPUT;
        } else if (key == KEY_ESC) {
            currentState = STATE_MENU;
        }
    } else if (currentState == STATE_NAME_INPUT) {
        if (key == 13 || key == '\r') { // Enter
            if (playerName.length() == 0) {
                playerName = "Driver";
            }
            initNewGame();
            currentState = STATE_PLAYING;
        } else if (key == 8 || key == 127) { // Backspace
            removeLastChar(&playerName);
        } else if (key == KEY_ESC) {
            currentState = STATE_TAXI_SELECT;
        } else if (key >= 32 && key <= 126 && (int)playerName.length() < 16) {
            playerName = playerName + (char)key;
        }
    } else if (currentState == STATE_PLAYING) {
        if (key == ' ' && !isPaused) {
            handlePickupOrDropoff();
        } else if (key == 'a' || key == 'A') {
            if (!isPaused) {
                autoMode = !autoMode;
                prevAutoRow = -1;
                prevAutoCol = -1;
                if (autoMode) {
                    setStatusMessage("AUTO mode ON!", 1800);
                } else {
                    setStatusMessage("AUTO mode OFF!", 1800);
                }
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
                statusMsgEndMs += pausedDuration;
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
            FreeMemory();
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

    // Convert mouse Y (top = 0) to OpenGL Y (bottom = 0)
    int gy = WIN_HEIGHT - y;

    if (currentState == STATE_MENU) {
        if (x >= 310 && x <= 710) {
            if (gy >= 490 && gy <= 560) {
                currentState = STATE_TAXI_SELECT;
            } else if (gy >= 390 && gy <= 460) {
                loadLeaderboard(topScores, topNames, &leaderboardCount);
                currentState = STATE_LEADERBOARD;
            } else if (gy >= 290 && gy <= 360) {
                FreeMemory();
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
                if (rand() % 2 == 0) {
                    playerTaxiColor = TAXI_YELLOW;
                } else {
                    playerTaxiColor = TAXI_RED;
                }
                playerName = "";
                currentState = STATE_NAME_INPUT;
            }
        }
    } else if (currentState == STATE_NAME_INPUT) {
        if (x >= 360 && x <= 660 && gy >= 280 && gy <= 345) {
            if (playerName.length() == 0) {
                playerName = "Driver";
            }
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
            moveOtherCars(now);

            if (autoMode) {
                stepAutoMode();
            } else {
                if (keyHeld[0])      attemptPlayerMove(0, -1, DIR_LEFT);
                else if (keyHeld[1]) attemptPlayerMove(0, 1, DIR_RIGHT);
                else if (keyHeld[2]) attemptPlayerMove(-1, 0, DIR_UP);
                else if (keyHeld[3]) attemptPlayerMove(1, 0, DIR_DOWN);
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
    AllocateMemory();
    loadLeaderboard(topScores, topNames, &leaderboardCount);

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 30);
    glutInitWindowSize(WIN_WIDTH, WIN_HEIGHT);
    glutCreateWindow("Rush Hour - PF Semester Project");
    SetCanvasSize(WIN_WIDTH, WIN_HEIGHT);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutSpecialUpFunc(NonPrintableKeysUp);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutTimerFunc(25, Timer, 0);

    glutMainLoop();
    FreeMemory();
    return 0;
}
