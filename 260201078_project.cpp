// Name: Muhammad Abbas
// Student ID: 260201078
// Section: Cs 07A

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include "util.h"

using namespace std;

string IntToString(int value) {
    ostringstream oss;
    oss << value;
    return oss.str();
}

// ==================== PRIORITY 2: MENU & LEADERBOARD ====================
const int MAX_SCORES = 5;
const string HIGHSCORE_FILE = "highscores.txt";

void LoadHighScores(string* names, int* scores, int* countPtr) {
    *countPtr = 0;
    ifstream inFile(HIGHSCORE_FILE.c_str());
    if (!inFile.is_open()) {
        return;
    }

    string tempName;
    int tempScore;
    while (*countPtr < MAX_SCORES && (inFile >> tempName >> tempScore)) {
        names[*countPtr] = tempName;
        scores[*countPtr] = tempScore;
        (*countPtr)++;
    }

    inFile.close();
}

void SaveHighScores(const string* names, const int* scores, int count) {
    ofstream outFile(HIGHSCORE_FILE.c_str(), ios::trunc);
    if (!outFile.is_open()) {
        cerr << "Error: Could not open " << HIGHSCORE_FILE << " for writing." << endl;
        return;
    }

    for (int i = 0; i < count; i++) {
        outFile << names[i] << " " << scores[i] << endl;
    }

    outFile.close();
}

void DisplayLeaderboard(const string* names, const int* scores, int count) {
    cout << "\n=== TOP 5 LEADERBOARD ===" << endl;
    if (count == 0) {
        cout << "Leaderboard is currently empty." << endl;
        return;
    }

    for (int i = 0; i < count; i++) {
        cout << (i + 1) << ". " << names[i] << " - " << scores[i] << endl;
    }
}

void UpdateHighScores(string* names, int* scores, int* countPtr,
                      const string& playerName, int newScore) {
    int count = *countPtr;

    if (count < MAX_SCORES) {
        names[count] = playerName;
        scores[count] = newScore;
        count++;
    } else if (newScore > scores[MAX_SCORES - 1]) {
        names[MAX_SCORES - 1] = playerName;
        scores[MAX_SCORES - 1] = newScore;
    } else {
        return;
    }

    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (scores[j] < scores[j + 1]) {
                int tmpScore = scores[j];
                scores[j] = scores[j + 1];
                scores[j + 1] = tmpScore;

                string tmpName = names[j];
                names[j] = names[j + 1];
                names[j + 1] = tmpName;
            }
        }
    }

    *countPtr = count;
    SaveHighScores(names, scores, *countPtr);
}

string ChooseTaxiColor() {
    int choice = 0;
    cout << "\nSelect Taxi Option:" << endl;
    cout << "1. Yellow Taxi" << endl;
    cout << "2. Red Taxi" << endl;
    cout << "3. Random Taxi Color" << endl;
    cout << "Enter choice (1-3): ";
    cin >> choice;

    if (choice == 1) {
        return "YELLOW";
    }
    if (choice == 2) {
        return "RED";
    }
    return (rand() % 2 == 0) ? "YELLOW" : "RED";
}

string EnterPlayerName() {
    string name;
    cout << "Enter player name (single word without spaces for file safety): ";
    cin >> name;
    return name;
}

// ==================== PRIORITY 3: 20x20 BOARD & GRAPHICS ====================
const int WIN_WIDTH = 1020;
const int WIN_HEIGHT = 840;
const int BOARD_SIZE = 20;
const int CELL_SIZE = 36;
const int BOARD_OFFSET_X = 150;
const int BOARD_OFFSET_Y = 20;

const int CELL_ROAD = 0;
const int CELL_BUILDING = 1;

const int MAX_OBSTACLES = 10;
const int MAX_PASSENGERS = 5;
const int MIN_PASSENGERS = 3;
const int GAME_DURATION_SEC = 180;
const int MAX_TOTAL_CARS = 14;

struct Entity {
    int row;
    int col;
    int type; // 0 = tree, 1 = box, or car color index
    bool active;
    bool overtakenByTaxi;
};

int** g_board = nullptr;
Entity g_allCars[MAX_TOTAL_CARS];
Entity g_obstacles[MAX_OBSTACLES];
Entity g_passengers[MAX_PASSENGERS];
int g_activePassengers = 0;
int g_activeCarCount = 6;

int g_taxiRow = 0;
int g_taxiCol = 0;
int g_taxiColorIndex = YELLOW;
string g_playerName = "Player";
string g_taxiLabel = "YELLOW";

// ==================== PRIORITY 4 & 5: GAMEPLAY, TRAFFIC & TIMER ====================
int g_score = 0;
int g_dropOffCount = 0;
int g_overtakeCount = 0;
bool g_hasPassenger = false;
int g_destRow = -1;
int g_destCol = -1;
int g_lastHitObstacleIdx = -1;
int g_lastHitCarIdx = -1;
int g_trafficIntervalMs = 450;
int g_remainingSeconds = GAME_DURATION_SEC;
bool g_gameOver = false;
bool g_leaderboardSaved = false;
int g_lastTaxiMoveMs = 0;
string g_statusMsg = "Use Arrow keys to drive, Spacebar near passenger to pick up.";

string g_savedNames[MAX_SCORES];
int g_savedScores[MAX_SCORES];
int g_savedScoreCount = 0;

int** AllocateBoard() {
    int** board = new int*[BOARD_SIZE];
    for (int r = 0; r < BOARD_SIZE; r++) {
        board[r] = new int[BOARD_SIZE];
    }
    return board;
}

void FreeBoard(int** board) {
    if (board == nullptr) return;
    for (int r = 0; r < BOARD_SIZE; r++) {
        delete[] board[r];
    }
    delete[] board;
}

void InitCityLayout(int** board) {
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            bool isRoad = (r == 0 || c == 0 || r == BOARD_SIZE - 1 || c == BOARD_SIZE - 1 ||
                           (r % 4 == 0) || (c % 4 == 0));
            board[r][c] = isRoad ? CELL_ROAD : CELL_BUILDING;
        }
    }
    board[0][0] = CELL_ROAD;
}

int CellLeftX(int col) {
    return BOARD_OFFSET_X + col * CELL_SIZE;
}

int CellBottomY(int row) {
    return BOARD_OFFSET_Y + (BOARD_SIZE - 1 - row) * CELL_SIZE;
}

int CellCenterX(int col) {
    return CellLeftX(col) + CELL_SIZE / 2;
}

int CellCenterY(int row) {
    return CellBottomY(row) + CELL_SIZE / 2;
}

bool IsAnyEntityAt(int r, int c, int ignoreCarIdx) {
    if (r == g_taxiRow && c == g_taxiCol) return true;
    for (int i = 0; i < MAX_TOTAL_CARS; i++) {
        if (i != ignoreCarIdx && g_allCars[i].active &&
            g_allCars[i].row == r && g_allCars[i].col == c) {
            return true;
        }
    }
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (g_obstacles[i].active && g_obstacles[i].row == r && g_obstacles[i].col == c) {
            return true;
        }
    }
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (g_passengers[i].active && g_passengers[i].row == r && g_passengers[i].col == c) {
            return true;
        }
    }
    return false;
}

void InitTrafficFleet(int initialActive) {
    int palette[] = {BLUE, GREEN, ORANGE, PURPLE, CYAN, PINK};
    g_activeCarCount = initialActive;
    if (g_activeCarCount > MAX_TOTAL_CARS) g_activeCarCount = MAX_TOTAL_CARS;

    for (int i = 0; i < MAX_TOTAL_CARS; i++) {
        g_allCars[i].active = false;
        g_allCars[i].overtakenByTaxi = false;
        g_allCars[i].type = palette[i % 6];
        if (i < g_activeCarCount) {
            for (int tries = 0; tries < 500; tries++) {
                int r = rand() % BOARD_SIZE;
                int c = rand() % BOARD_SIZE;
                if (g_board[r][c] == CELL_ROAD && !IsAnyEntityAt(r, c, i)) {
                    g_allCars[i].row = r;
                    g_allCars[i].col = c;
                    g_allCars[i].active = true;
                    break;
                }
            }
        }
    }
}

void PlaceRandomEntities(int** board, int taxiR, int taxiC,
                         Entity* obstacles, int obsCount,
                         Entity* passengers, int passCount,
                         int& activePassOut) {
    for (int i = 0; i < obsCount; i++) {
        obstacles[i].active = false;
        obstacles[i].overtakenByTaxi = false;
        obstacles[i].type = i % 2;
        for (int tries = 0; tries < 500; tries++) {
            int r = rand() % BOARD_SIZE;
            int c = rand() % BOARD_SIZE;
            if (board[r][c] == CELL_ROAD && !IsAnyEntityAt(r, c, -1)) {
                obstacles[i].row = r;
                obstacles[i].col = c;
                obstacles[i].active = true;
                break;
            }
        }
    }

    InitTrafficFleet(6);

    activePassOut = MIN_PASSENGERS + (rand() % (MAX_PASSENGERS - MIN_PASSENGERS + 1));
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        passengers[i].active = false;
        passengers[i].overtakenByTaxi = false;
    }
    for (int i = 0; i < activePassOut; i++) {
        for (int tries = 0; tries < 500; tries++) {
            int r = rand() % BOARD_SIZE;
            int c = rand() % BOARD_SIZE;
            if (board[r][c] == CELL_ROAD && !IsAnyEntityAt(r, c, -1)) {
                passengers[i].row = r;
                passengers[i].col = c;
                passengers[i].type = 0;
                passengers[i].active = true;
                break;
            }
        }
    }
}

void DrawCarShape(int cx, int cy, int colorIndex) {
    int bodyW = 24;
    int bodyH = 14;
    DrawRectangle(cx - bodyW / 2, cy - bodyH / 2, bodyW, bodyH, colors[colorIndex]);
    DrawCircle(cx - 7, cy - bodyH / 2 - 2, 3.5f, colors[BLACK]);
    DrawCircle(cx + 7, cy - bodyH / 2 - 2, 3.5f, colors[BLACK]);
}

void DrawStickFigure(int cx, int cy) {
    int headY = cy + 8;
    DrawCircle(cx, headY, 3.5f, colors[BLUE]);
    DrawLine(cx, headY - 3, cx, cy - 3, 2, colors[BLUE]);
    DrawLine(cx - 5, cy + 2, cx + 5, cy + 2, 2, colors[BLUE]);
    DrawLine(cx, cy - 3, cx - 5, cy - 11, 2, colors[BLUE]);
    DrawLine(cx, cy - 3, cx + 5, cy - 11, 2, colors[BLUE]);
}

void DrawObstacleShape(int cx, int cy, int type) {
    if (type == 0) {
        DrawRectangle(cx - 2, cy - 10, 4, 10, colors[BROWN]);
        DrawCircle(cx, cy + 4, 7.0f, colors[GREEN]);
    } else {
        DrawSquare(cx - 7, cy - 7, 14, colors[BROWN]);
        DrawLine(cx - 7, cy - 7, cx + 7, cy + 7, 1, colors[BLACK]);
    }
}

void DrawDestinationHighlight() {
    if (g_hasPassenger && g_destRow >= 0 && g_destCol >= 0) {
        int x = CellLeftX(g_destCol);
        int y = CellBottomY(g_destRow);
        DrawSquare(x + 2, y + 2, CELL_SIZE - 4, colors[GREEN]);
    }
}

void DrawBoardAndEntities() {
    if (g_board == nullptr) return;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int x = CellLeftX(c);
            int y = CellBottomY(r);
            if (g_board[r][c] == CELL_BUILDING) {
                DrawSquare(x, y, CELL_SIZE, colors[BLACK]);
            } else {
                DrawSquare(x, y, CELL_SIZE, colors[WHITE]);
                DrawLine(x, y, x + CELL_SIZE, y, 1, colors[LIGHT_GRAY]);
                DrawLine(x, y, x, y + CELL_SIZE, 1, colors[LIGHT_GRAY]);
            }
        }
    }

    DrawDestinationHighlight();

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (g_obstacles[i].active) {
            DrawObstacleShape(CellCenterX(g_obstacles[i].col),
                              CellCenterY(g_obstacles[i].row),
                              g_obstacles[i].type);
        }
    }

    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (g_passengers[i].active) {
            DrawStickFigure(CellCenterX(g_passengers[i].col),
                            CellCenterY(g_passengers[i].row));
        }
    }

    for (int i = 0; i < MAX_TOTAL_CARS; i++) {
        if (g_allCars[i].active) {
            DrawCarShape(CellCenterX(g_allCars[i].col),
                         CellCenterY(g_allCars[i].row),
                         g_allCars[i].type);
        }
    }

    DrawCarShape(CellCenterX(g_taxiCol), CellCenterY(g_taxiRow), g_taxiColorIndex);
}

int CountActivePassengers() {
    int count = 0;
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (g_passengers[i].active) count++;
    }
    return count;
}

void SpawnSinglePassengerIfNeeded() {
    while (CountActivePassengers() < MIN_PASSENGERS) {
        int slot = -1;
        for (int i = 0; i < MAX_PASSENGERS; i++) {
            if (!g_passengers[i].active) {
                slot = i;
                break;
            }
        }
        if (slot == -1) break;

        for (int tries = 0; tries < 500; tries++) {
            int r = rand() % BOARD_SIZE;
            int c = rand() % BOARD_SIZE;
            if (g_board[r][c] == CELL_ROAD && !IsAnyEntityAt(r, c, -1)) {
                g_passengers[slot].row = r;
                g_passengers[slot].col = c;
                g_passengers[slot].type = 0;
                g_passengers[slot].overtakenByTaxi = false;
                g_passengers[slot].active = true;
                break;
            }
        }
    }
    g_activePassengers = CountActivePassengers();
}

void PickRandomDestination(int pickupR, int pickupC) {
    g_destRow = -1;
    g_destCol = -1;

    for (int tries = 0; tries < 1000; tries++) {
        int r = rand() % BOARD_SIZE;
        int c = rand() % BOARD_SIZE;
        if (g_board[r][c] != CELL_ROAD) continue;
        if (r == pickupR && c == pickupC) continue;
        if (r == g_taxiRow && c == g_taxiCol) continue;

        bool blockedByObstacle = false;
        for (int i = 0; i < MAX_OBSTACLES; i++) {
            if (g_obstacles[i].active && g_obstacles[i].row == r && g_obstacles[i].col == c) {
                blockedByObstacle = true;
                break;
            }
        }
        if (blockedByObstacle) continue;

        g_destRow = r;
        g_destCol = c;
        return;
    }
}

bool IsAdjacent(int r1, int c1, int r2, int c2) {
    int dr = abs(r1 - r2);
    int dc = abs(c1 - c2);
    return (dr + dc == 1);
}

void SpawnOneExtraCarIfPossible() {
    for (int i = 0; i < MAX_TOTAL_CARS; i++) {
        if (!g_allCars[i].active) {
            int palette[] = {BLUE, GREEN, ORANGE, PURPLE, CYAN, PINK};
            g_allCars[i].type = palette[i % 6];
            g_allCars[i].overtakenByTaxi = false;
            for (int tries = 0; tries < 500; tries++) {
                int r = rand() % BOARD_SIZE;
                int c = rand() % BOARD_SIZE;
                if (g_board[r][c] == CELL_ROAD && !IsAnyEntityAt(r, c, i)) {
                    g_allCars[i].row = r;
                    g_allCars[i].col = c;
                    g_allCars[i].active = true;
                    g_activeCarCount++;
                    return;
                }
            }
        }
    }
}

void ApplyDropOffDifficultyScaling() {
    if (g_dropOffCount > 0 && g_dropOffCount % 2 == 0) {
        SpawnOneExtraCarIfPossible();
        g_trafficIntervalMs -= 40;
        if (g_trafficIntervalMs < 160) {
            g_trafficIntervalMs = 160;
        }
        g_statusMsg = "Drop-off milestone! +1 traffic car and faster traffic.";
    }
}

void HandleSpacebar() {
    if (g_gameOver) return;

    if (!g_hasPassenger) {
        for (int i = 0; i < MAX_PASSENGERS; i++) {
            if (g_passengers[i].active &&
                IsAdjacent(g_taxiRow, g_taxiCol, g_passengers[i].row, g_passengers[i].col)) {
                int pRow = g_passengers[i].row;
                int pCol = g_passengers[i].col;
                g_passengers[i].active = false;
                g_hasPassenger = true;
                PickRandomDestination(pRow, pCol);
                SpawnSinglePassengerIfNeeded();
                g_statusMsg = "Passenger picked up! Go to GREEN cell and press Spacebar.";
                return;
            }
        }
        g_statusMsg = "Move next to a passenger first to pick up.";
    } else {
        if (g_taxiRow == g_destRow && g_taxiCol == g_destCol) {
            g_score += 10;
            g_dropOffCount++;
            g_hasPassenger = false;
            g_destRow = -1;
            g_destCol = -1;
            SpawnSinglePassengerIfNeeded();
            g_statusMsg = "Drop-off complete! +10 points.";
            ApplyDropOffDifficultyScaling();
        } else {
            g_statusMsg = "Cannot drop off here! Go to the GREEN destination cell.";
        }
    }
}

void CheckOvertakesAfterMove(int oldR, int oldC, int newR, int newC) {
    for (int i = 0; i < MAX_TOTAL_CARS; i++) {
        if (!g_allCars[i].active) continue;

        int carR = g_allCars[i].row;
        int carC = g_allCars[i].col;

        if (abs(newR - carR) > 2 && abs(newC - carC) > 2) {
            g_allCars[i].overtakenByTaxi = false;
            continue;
        }

        if (!g_allCars[i].overtakenByTaxi) {
            bool passedRow = (oldR == carR && newR == carR &&
                              ((oldC < carC && newC > carC) || (oldC > carC && newC < carC)));
            bool passedCol = (oldC == carC && newC == carC &&
                              ((oldR < carR && newR > carR) || (oldR > carR && newR < carR)));

            if (passedRow || passedCol) {
                g_score += 1;
                g_overtakeCount++;
                g_allCars[i].overtakenByTaxi = true;
                g_statusMsg = "Overtake! +1 point.";
            }
        }
    }
}

void TryMoveTaxi(int dRow, int dCol) {
    if (g_gameOver) return;

    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    int moveCooldownMs = (g_taxiLabel == "YELLOW") ? 70 : 120;
    if (nowMs - g_lastTaxiMoveMs < moveCooldownMs) {
        return;
    }
    g_lastTaxiMoveMs = nowMs;

    int oldR = g_taxiRow;
    int oldC = g_taxiCol;
    int nextR = g_taxiRow + dRow;
    int nextC = g_taxiCol + dCol;

    if (nextR < 0 || nextR >= BOARD_SIZE || nextC < 0 || nextC >= BOARD_SIZE) {
        g_statusMsg = "Edge of city reached.";
        return;
    }

    if (g_board[nextR][nextC] == CELL_BUILDING) {
        g_statusMsg = "Blocked by building! Stay on roads.";
        return;
    }

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        if (g_obstacles[i].active && g_obstacles[i].row == nextR && g_obstacles[i].col == nextC) {
            if (g_lastHitObstacleIdx != i) {
                int penalty = (g_taxiLabel == "RED") ? -2 : -4;
                g_score += penalty;
                g_lastHitObstacleIdx = i;
                g_statusMsg = "Hit obstacle! " + IntToString(penalty) + " points.";
            }
            return;
        }
    }
    g_lastHitObstacleIdx = -1;

    for (int i = 0; i < MAX_TOTAL_CARS; i++) {
        if (g_allCars[i].active && g_allCars[i].row == nextR && g_allCars[i].col == nextC) {
            if (g_lastHitCarIdx != i) {
                int penalty = (g_taxiLabel == "RED") ? -3 : -2;
                g_score += penalty;
                g_lastHitCarIdx = i;
                g_statusMsg = "Hit another car! " + IntToString(penalty) + " points.";
            }
            return;
        }
    }
    g_lastHitCarIdx = -1;

    g_taxiRow = nextR;
    g_taxiCol = nextC;

    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (g_passengers[i].active && g_passengers[i].row == nextR && g_passengers[i].col == nextC) {
            g_score -= 5;
            g_passengers[i].active = false;
            SpawnSinglePassengerIfNeeded();
            g_statusMsg = "Hit a person! -5 points.";
            break;
        }
    }

    CheckOvertakesAfterMove(oldR, oldC, g_taxiRow, g_taxiCol);
}

void StepTrafficCars() {
    if (g_gameOver || g_board == nullptr) return;

    int drOptions[4] = {-1, 1, 0, 0};
    int dcOptions[4] = {0, 0, -1, 1};

    for (int i = 0; i < MAX_TOTAL_CARS; i++) {
        if (!g_allCars[i].active) continue;

        int validDirs[4];
        int validCount = 0;
        for (int d = 0; d < 4; d++) {
            int nr = g_allCars[i].row + drOptions[d];
            int nc = g_allCars[i].col + dcOptions[d];
            if (nr >= 0 && nr < BOARD_SIZE && nc >= 0 && nc < BOARD_SIZE &&
                g_board[nr][nc] == CELL_ROAD && !IsAnyEntityAt(nr, nc, i)) {
                validDirs[validCount++] = d;
            }
        }

        if (validCount > 0) {
            int chosen = validDirs[rand() % validCount];
            g_allCars[i].row += drOptions[chosen];
            g_allCars[i].col += dcOptions[chosen];
        }
    }
}

void FinishGameAndSaveScore() {
    if (g_leaderboardSaved) return;
    g_gameOver = true;
    g_leaderboardSaved = true;

    UpdateHighScores(g_savedNames, g_savedScores, &g_savedScoreCount,
                     g_playerName, g_score);
    cout << "\n=== GAME OVER ===" << endl;
    cout << "Player: " << g_playerName << " | Final Score: " << g_score << endl;
    cout << "Outcome: " << ((g_score >= 100) ? "YOU WIN!" : "YOU LOSE!") << endl;
    DisplayLeaderboard(g_savedNames, g_savedScores, g_savedScoreCount);
}

void TrafficTimerCallback(int value) {
    StepTrafficCars();
    glutPostRedisplay();
    if (!g_gameOver) {
        glutTimerFunc(g_trafficIntervalMs, TrafficTimerCallback, 0);
    }
}

void SecondTimerCallback(int value) {
    if (!g_gameOver) {
        if (g_remainingSeconds > 0) {
            g_remainingSeconds--;
        }
        if (g_remainingSeconds <= 0) {
            FinishGameAndSaveScore();
        }
        glutPostRedisplay();
        if (!g_gameOver) {
            glutTimerFunc(1000, SecondTimerCallback, 0);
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

void GameDisplay() {
    glClearColor(0.18f, 0.18f, 0.22f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    string hud = "Player: " + g_playerName +
                 "  Taxi: " + g_taxiLabel +
                 "  Time: " + IntToString(g_remainingSeconds) + "s" +
                 "  Score: " + IntToString(g_score) +
                 "  Drops: " + IntToString(g_dropOffCount) +
                 "  Overtakes: " + IntToString(g_overtakeCount);
    DrawString(20, WIN_HEIGHT - 28, hud, colors[WHITE]);
    DrawString(20, WIN_HEIGHT - 52, g_statusMsg, colors[YELLOW]);

    DrawBoardAndEntities();

    if (g_gameOver) {
        string outcome = (g_score >= 100) ? "GAME OVER - YOU WIN! (Score >= 100)"
                                          : "GAME OVER - YOU LOSE! (Score < 100)";
        DrawSquare(230, WIN_HEIGHT / 2 - 45, 560, colors[BLACK]);
        DrawString(260, WIN_HEIGHT / 2 + 5, outcome,
                   (g_score >= 100) ? colors[GREEN] : colors[RED]);
        DrawString(260, WIN_HEIGHT / 2 - 22,
                   "Final Score: " + IntToString(g_score) + "   Press ESC to exit",
                   colors[WHITE]);
    }

    glutSwapBuffers();
}

void SpecialKeys(int key, int x, int y) {
    if (key == GLUT_KEY_UP) {
        TryMoveTaxi(-1, 0);
    } else if (key == GLUT_KEY_DOWN) {
        TryMoveTaxi(1, 0);
    } else if (key == GLUT_KEY_LEFT) {
        TryMoveTaxi(0, -1);
    } else if (key == GLUT_KEY_RIGHT) {
        TryMoveTaxi(0, 1);
    }
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y) {
    if (key == 27) { // ESC
        FinishGameAndSaveScore();
        FreeBoard(g_board);
        g_board = nullptr;
        exit(0);
    } else if (key == ' ') {
        HandleSpacebar();
    }
    glutPostRedisplay();
}

int main(int argc, char* argv[]) {
    srand((unsigned int)time(0));

    LoadHighScores(g_savedNames, g_savedScores, &g_savedScoreCount);

    int menuChoice = 0;
    cout << "1. View Leaderboard" << endl;
    cout << "2. Start Game" << endl;
    cout << "Enter choice: ";
    cin >> menuChoice;

    if (menuChoice == 1) {
        DisplayLeaderboard(g_savedNames, g_savedScores, g_savedScoreCount);
    }

    g_taxiLabel = ChooseTaxiColor();
    g_taxiColorIndex = (g_taxiLabel == "RED") ? RED : YELLOW;
    g_playerName = EnterPlayerName();

    cout << "\nStarting Rush Hour for " << g_playerName
         << " with " << g_taxiLabel << " taxi!" << endl;

    g_board = AllocateBoard();
    InitCityLayout(g_board);
    g_taxiRow = 0;
    g_taxiCol = 0;

    PlaceRandomEntities(g_board, g_taxiRow, g_taxiCol,
                        g_obstacles, MAX_OBSTACLES,
                        g_passengers, MAX_PASSENGERS,
                        g_activePassengers);

    InitRandomizer();
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(WIN_WIDTH, WIN_HEIGHT);
    glutCreateWindow("Rush Hour - 260201078");
    SetCanvasSize(WIN_WIDTH, WIN_HEIGHT);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(SpecialKeys);
    glutKeyboardFunc(PrintableKeys);
    glutTimerFunc(g_trafficIntervalMs, TrafficTimerCallback, 0);
    glutTimerFunc(1000, SecondTimerCallback, 0);

    glutMainLoop();

    FreeBoard(g_board);
    return 0;
}