# Rush Hour — PF Semester Project

**Course:** Programming Fundamentals (CS07) – Fall 2026  
**Institution:** Institute of Space Technology, Islamabad  
**Instructor:** Muhammad Usman Khan

## Team Members
- **Imama Mazhar** — `260201047` (Section B): Core game logic, 20×20 random board generation, dynamic parallel arrays, scoring & penalties
- **Hania Khalid** — `260201077` (Section B): Graphics & UI setup, restart (`R`) feature, build/VS Code configuration & testing

## About the Project
Rush Hour is a single-player 2D taxi game built in C++ using OpenGL/GLUT on top of the provided starter code (`util.h` and `game.cpp`). It uses core first-semester PF concepts: basic C++ control flow, functions, pointers, dynamic memory allocation (`new[]`/`delete[]`), and file handling (`highscores.txt`) — without structs, enums, classes, or BFS.

## Features
- Start menu with clickable buttons, keyboard shortcuts, and top-5 leaderboard (`highscores.txt`)
- Yellow taxi (faster), red taxi (lower obstacle penalty), or random selection
- Player name input before starting
- 20×20 randomly generated board (65% white roads, 35% black buildings) with connected main streets and avenues so all corners are reachable
- Trees, wooden boxes, and 3–5 waiting stick-figure passengers
- Moving traffic cars (no red, yellow, or orange) that increase in count and speed every 2 drop-offs
- Scoring: `+10` per drop-off, `+1` per overtake, `-5` for hitting a passenger, and taxi-specific penalties for obstacles and cars
- Simple AUTO mode (`A`) using neighbor distance checks
- 3-minute countdown timer, restart (`R`), and win/lose result screen (`100+` points wins)

## Controls
| Key / Input | Action |
|-------------|--------|
| Arrow Keys | Move taxi |
| Spacebar | Pick up adjacent passenger / Drop off at green destination |
| `A` | Toggle AUTO mode |
| `R` | Restart with a new random board |
| `M` | Return to menu |
| Mouse Click | Click menu & screen buttons |
| `ESC` | Exit / Back |

## How to Run (with Starter Files on Linux)
```bash
bash install-libraries.sh
make
./game
```
