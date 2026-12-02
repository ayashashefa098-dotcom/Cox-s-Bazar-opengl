# Cox's Bazar Sea Beach — OpenGL Animation

A 2D animated scene of **Cox's Bazar Sea Beach** built in C++ using OpenGL / GLUT.

## Features
- **Dynamic Day-Night Cycle (64-second story loop):** Smooth transitions across Morning, Rainstorm, Sunset, and Starry Night.
- **Animated Ocean & Shore:** Multi-layered waves, dynamic sunlight/moonlight reflections, shoreline swash, and foam particles.
- **Interactive Controls & Wildlife:**
  - `1` — Day mode
  - `2` — Night mode
  - `3` — Sunset mode
  - `0` — Auto timeline mode
  - `Space` — Pause / Resume
  - `R` — Reset scene
  - `Left Click` — Spawn water splash ripples
  - `Esc` — Exit

## How to Compile & Run

### Linux (GCC)
```bash
g++ coxs_bazar.cpp -o coxs_bazar -lGL -lGLU -lglut
./coxs_bazar
```

### Windows (MinGW / Code::Blocks)
```bash
g++ coxs_bazar.cpp -o coxs_bazar.exe -lfreeglut -lopengl32 -lglu32
coxs_bazar.exe
```
