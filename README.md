# opengl-micro-engine

A small OpenGL engine I wrote in C++ together with Mitch van den Broek, plus a rollercoaster demo that runs on it.

The engine part does the window and input (GLFW), a fly camera, meshes and some basic primitives, glTF loading, mouse picking, and a post-processing pass with bloom and a couple of screen effects.

The demo is a cart going around a spline track with rails. There's a day-night cycle, lamp posts that flicker at night, and some procedural grass. You can click the button on the control post to switch the track to the other loop.

## Building

You need CMake, Ninja, GLFW 3.4, GLM and a C++20 compiler. Then:

```
./run.sh
```

If you use Nix there's a flake, so `nix develop` (or direnv) gets you everything.

## Controls

- WASD to move, space and ctrl for up and down, shift to go faster
- hold left mouse to look around
- C rides along in the cart
- up and down arrows change the cart speed
- 1, 2, 3 switch between no effect, blur and edges
- B turns bloom on or off
- T pauses the day-night cycle, N jumps between day and night.
