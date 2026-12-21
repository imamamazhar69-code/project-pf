# Rush Hour — PF Semester Project (CS07, Fall 2026)

- **Student A:** Imama Mazhar (`260201047`) — Section B
- **Student B:** Hania Khalid (`260201077`) — Section B
- **Course:** Programming Fundamentals (CS07) – Fall 2026, IST Islamabad
- **Instructor:** Muhammad Usman Khan
- **Submission Deadline:** Sunday, **27th December 2026**, 11:59 PM (on Microsoft Teams)

---

## 1. How to Run the Game in VS Code

1. Open **VS Code** → **File** → **Open Folder...** → select `RushHour-PF-Project`.
2. Press **`Ctrl + Shift + B`** to build `rush_hour.exe` (uses `.vscode/tasks.json`).
3. Run the game by either:
   - Double-clicking `run_game.bat`, **or**
   - Running `.\rush_hour.exe` in the VS Code terminal.

### Controls
| Key | Action |
|-----|--------|
| `Arrow Keys` | Drive taxi (Up / Down / Left / Right) |
| `Space` | Pick up adjacent passenger / Drop off at **GREEN** destination |
| `A` | Toggle **AUTO Mode** (follows BFS shortest path!) |
| `P` | Pause / Resume game |
| `R` | Restart with a brand-new random board |
| `M` | Return to Main Menu |
| `ESC` | Exit (or go back from Name Entry) |

---

## 2. How GitHub Works (1 Repo, Multiple Branches — NOT 2 Repos!)

You only need **ONE GitHub repository** (`project-pf`), with **branches** inside it:
- **`main`** — stable combined code that Sir checks
- **`imama-dev`** — Imama's daily work branch
- **`hania-dev`** — Hania's daily work branch

Each day, push your changes to your branch (or open a **Pull Request** on GitHub to merge into `main`).

### Suggested 4-Day 50/50 Work Split (Dec 21 – Dec 25, leaving Dec 26–27 for testing & demo prep)

| Day | Imama (`imama-dev`) | Hania (`hania-dev`) |
|-----|---------------------|---------------------|
| **Day 1** | Setup, constants, structs, dynamic memory (`allocateBoard`, `cleanupGameMemory`), random 35%/65% board generator + connectivity check | Drawing helpers (`drawRect`, `drawCircle`, `drawRoundRect`, `drawCarGraphic`), white road / black building board renderer |
| **Day 2** | Start Menu, Taxi Color Selection (Yellow/Red/Random), Player Name Entry, Leaderboard file handling (`highscores.txt`) | Taxi arrow-key movement, Yellow vs Red speeds, Obstacle (tree/box) & Waiting passenger stick-figure graphics |
| **Day 3** | Passenger pickup/drop-off (`Space`), GREEN destination generation, overtake bonus (+1), penalties & collision cooldowns | Moving traffic cars AI (no red/yellow), +1 car & faster speed every 2 drop-offs, 3-minute timer & HUD sidebar |
| **Day 4** | Bonus: BFS shortest path + live GPS route overlay | Bonus: AUTO mode driving, Game Over / Win screen, final testing & viva rehearsal |

### Daily Git Push Commands (Run in VS Code Terminal)
```powershell
git add 260201047_project.cpp README.md
git commit -m "Day 1: board generation and dynamic memory"
git push -u origin main
```
*(In VS Code, you can also click the **Source Control** icon on the left sidebar → stage changes with `+` → type a short message → click **Commit** → click **Sync / Push**!)*

---

## 3. Viva Study Guide (How the Code Works)

Review these key functions in `260201047_project.cpp` before your demo:

| Rubric Item | Where to Look | What It Does |
|-------------|---------------|--------------|
| **Dynamic Memory (`G3`)** | `allocateBoard`, `freeBoard`, `allocateGameEntities`, `addOneTrafficCar`, `cleanupGameMemory` | Uses `new int*[20]` / `new int[20]` for the 20×20 board, `new[]` for obstacles, passengers, cars, and BFS path; dynamically resizes `cars` when +1 car spawns every 2 drops; frees everything with `delete[]`. |
| **Pointers (`G2`)** | `applyPenalty(GameState* state, ...)`, `loadHighScores(..., int* outCount)`, `tryMoveTaxi`, `checkOvertake` | Passes structs and output values by pointer (`->` access) so functions modify real game state directly. |
| **File Handling (`G4`)** | `loadHighScores`, `saveHighScores`, `updateLeaderboard` | Reads/writes top 5 scores & names in `highscores.txt` using `ifstream`/`ofstream`, checks `is_open()`, handles missing file on first run, sorts descending, closes files explicitly. |
| **Random Board 35%/65% (`X3`)** | `generateRandomBoard`, `verifyBoardConnectivity` | Starts with 400 road cells and places exactly 140 building cells (35%), verifying after each placement via BFS that all 4 corners and all 260 roads (65%) remain connected. |
| **BFS Shortest Path (`X2`)** | `computeShortestPathBFS`, `updateGuidePath`, `drawShortestPathOverlay` | Breadth-First Search finds the shortest obstacle-free (and car-avoiding) route from the taxi to the GREEN destination or nearest passenger and draws it on the road. |
| **AUTO Mode (`X1`)** | `stepAutoMode` | Press `A` to toggle; automatically picks up adjacent passengers, computes BFS path, waits if a moving car enters the next cell, and drops off at the GREEN destination. |
| **Collision Cooldowns (`D4`)** | `tryMoveTaxi`, `moveTrafficCars`, `updateGameTick` | Each obstacle, passenger, and car tracks `hitCooldownMs` (and `overtakeCooldownMs` for overtaking), preventing repeated per-frame penalty/score spam. |

---

## 4. Final Submission Checklist (Due Sun, Dec 27, 2026 — 11:59 PM)

- [ ] Confirm with Sir whether **each partner submits individually** (if yes, Hania should save a copy named `260201077_project.cpp` with her ID at the top!) or one submission per pair.
- [ ] Check the top comment header in every `.cpp` file contains **Name, Roll No., and Section**.
- [ ] Put **`.cpp` files ONLY** inside the submission `.zip` (NO `.exe`, NO `.dll`, NO `.o`, NO `highscores.txt`).
- [ ] Submit on **Microsoft Teams** before 11:59 PM (no email submissions).
- [ ] Print and fill out the **Self** column of `Evaluation Form.pdf` for the demo.
