# Rush Hour — PF Semester Project

**Course:** Programming Fundamentals (CS07) – Fall 2026  
**Institution:** Institute of Space Technology, Islamabad  
**Instructor:** Muhammad Usman Khan

## Team Members
- **Imama Mazhar** — `260201047` (Section B): Core game logic, 20×20 board generation, dynamic memory, scoring & penalties
- **Hania Khalid** — `260201077` (Section B): Graphics & UI setup, build/VS Code configuration, starter library integration & testing

## About the Project
Rush Hour is a single-player 2D taxi game built in C++ using OpenGL/GLUT on top of the provided starter code (`util.h` and `game.cpp`). The player drives a yellow or red taxi on a 20×20 city grid, picks up waiting passengers, avoids obstacles and moving traffic, and drops passengers off at highlighted green destinations within 3 minutes to score 100 or more points.

## Features
- Start menu with top-5 leaderboard saved in `highscores.txt`
- Yellow taxi (faster), red taxi (lower obstacle penalty), or random selection
- Player name input before starting
- 20×20 board with white roads (65%), black buildings (35%), trees, boxes, and 3–5 waiting passengers
- Moving traffic cars (excluding red and yellow) that increase in number and speed every 2 drop-offs
- Scoring: `+10` per drop-off, `+1` per overtake, `-5` for hitting a passenger, and taxi-specific penalties for obstacles and cars
- 3-minute countdown timer and win/lose result screen

## Controls
| Key / Input | Action |
|-------------|--------|
| Arrow Keys | Move taxi |
| Spacebar | Pick up adjacent passenger / Drop off at green destination |
| `A` | Toggle AUTO mode (BFS shortest path) |
| `P` | Pause / Resume |
| `M` | Return to menu |
| Mouse Click | Click menu & screen buttons |
| `ESC` | Exit / Back |

## How to Run (with Starter Files on Linux)
```bash
bash install-libraries.sh
make
./game
```
