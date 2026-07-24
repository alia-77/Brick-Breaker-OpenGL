# Brick Breaker (OpenGL / GLUT)

A brick breaker game built in C++ with OpenGL and GLUT. Single self-contained file, no external assets.

Visually this is a course project, not a design showcase, most of the UI is plain shapes and stroke fonts. The parts I actually like: the animated rainbow brick wall on the main menu, the particle burst when a brick breaks (colored to match the brick), and the confetti on the win screen.

## Features

- Full game state machine: start menu, difficulty select, how-to-play, settings, playing, paused, game over, win
- 3 difficulty levels, each with a different timer (5:00 / 3:00 / 1:00) and ball speed
- Customizable paddle and ball color from the settings menu
- Particle effects on brick collision, color-matched to the destroyed brick, with basic gravity and fade-out
- Screen shake on brick hits and game over
- Animated rainbow brick wall background on the main menu (HSV-cycled color wave)
- Confetti burst on winning
- Mouse and keyboard controls (arrow keys, mouse drag, or click-based menus)

## Controls

- Arrow keys or mouse to move the paddle
- Space to launch the ball
- P to pause / resume
- Q or Esc to quit

## Build & run

Requires the GLUT/freeglut development library, which can be a bit fiddly to set up depending on OS.

**Linux:**
```bash
sudo apt install freeglut3-dev
g++ BrickBreaker.cpp -o BrickBreaker -lGL -lGLU -lglut
./BrickBreaker
```

**Windows:** GLUT linking on native Windows can be inconsistent across toolchains. MSYS2 tends to be the smoothest path:
```bash
pacman -S mingw-w64-x86_64-freeglut
g++ BrickBreaker.cpp -o BrickBreaker.exe -lfreeglut -lopengl32 -lglu32
```
WSL also works well if you have it, since it behaves like standard Linux above.

## Stack
C++, OpenGL, GLUT