# Spinning Cube

Spinning 3D wireframe cube rendered as ASCII in C.

A small, self-contained demo written in **pure C** — no external libraries,
just the standard library and POSIX. Part of the [Corg-Labs](https://github.com/Corg-Labs)
collection of single-file C programs.

---

## How It Works

1. Eight cube vertices are rotated around the X and Y axes each frame
2. Points are projected to 2D with a simple perspective divide
3. The twelve edges are rasterised with a linear line walk
4. The frame buffer is redrawn in place using ANSI cursor-home

---

## Build

```
gcc cube.c -o cube -lm
```

## Run

```
./cube
```

## Controls

Press **Ctrl-C** to quit.
