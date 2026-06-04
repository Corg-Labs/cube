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

## Tutorial

A walkthrough of how the rendering pipeline works, from raw geometry to pixels on
the terminal, using the actual source code in `cube.c`.

### 1. Defining the Cube Geometry

The cube is represented as eight vertices in 3D space and twelve edges that
connect them. Vertices sit at every combination of ±1 on the three axes, forming
a unit cube centred at the origin:

```c
double v[8][3] = {
    {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
    {-1,-1, 1},{1,-1, 1},{1,1, 1},{-1,1, 1}};
int e[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
```

Each element of `e` names two vertex indices. The first four edges form the back
face, the next four the front face, and the final four are the connecting pillars.

### 2. Rotating the Vertices Each Frame

On every frame the angle accumulator `a` is incremented by `0.05` radians. Every
vertex is rotated around the Y axis first, then around the X axis at `0.7×` the
speed to produce a visually interesting tumble:

```c
double xz =  x*cos(a) - z*sin(a);   /* rotate around Y */
double zz =  x*sin(a) + z*cos(a);
double yz =  y*cos(a*0.7) - zz*sin(a*0.7); /* rotate around X */
zz        =  y*sin(a*0.7) + zz*cos(a*0.7);
```

`xz`, `yz`, and `zz` are the rotated X, Y, and Z coordinates for that vertex and
are used in the projection step that follows.

### 3. Perspective Projection

A simple perspective divide converts the rotated 3D coordinates into 2D screen
coordinates. A virtual camera sits `d = 4.0` units along the Z axis. The further
a point is from the camera, the smaller the scale factor `f`:

```c
double d = 4.0;
double f = d / (d + zz);
p[i][0] = xz * f * 18.0;
p[i][1] = yz * f * 18.0;
```

The constant `18.0` stretches the projected coordinates to fill the 80×40
character buffer. The result is stored in `p[i]`, a 2D array of projected vertex
positions.

### 4. Rasterising Edges with a Linear Line Walk

With all eight vertices projected, every edge is drawn by walking linearly
between the two projected endpoints. The number of steps equals the longer
axis-aligned span so no pixel is skipped:

```c
static void line(double x0,double y0,double x1,double y1){
    double dx = x1-x0, dy = y1-y0;
    double steps = fmax(fabs(dx), fabs(dy));
    if (steps < 1) steps = 1;
    for (int i = 0; i <= steps; i++){
        double t = i/steps;
        plot(x0+dx*t, y0+dy*t);
    }
}
```

`plot` converts the floating-point screen coordinates to integer indices, offsets
by half the buffer dimensions to place the origin at the centre, and writes `'#'`
into the cell if it is in bounds:

```c
static void plot(double x, double y){
    int sx = (int)(x + W/2.0);
    int sy = (int)(y + H/2.0);
    if (sx >= 0 && sx < W && sy >= 0 && sy < H) screen[sy][sx] = '#';
}
```

### 5. The Frame Buffer and Rendering Loop

The frame buffer is a flat 2D array of characters, initialised to spaces at the
start of every frame:

```c
static char screen[H][W];
// ...
memset(screen, ' ', sizeof(screen));
```

After all twelve edges are rasterised the terminal cursor is jumped back to the
top-left with the ANSI escape `\033[H`, and each row is written out in one call
so the display updates in place without flickering:

```c
printf("\033[H");
for (int yy = 0; yy < H; yy++){ fwrite(screen[yy], 1, W, stdout); putchar('\n'); }
fflush(stdout);
```

### 6. Timing and Clean Exit

`usleep(40000)` pauses for 40 ms between frames, giving roughly 25 frames per
second. The angle is incremented after each sleep:

```c
a += 0.05;
usleep(40000);
```

A `SIGINT` handler sets the `running` flag to `0`, which exits the loop. The
clean-up sequence re-enables the cursor and clears the screen before the process
returns:

```c
static volatile int running = 1;
static void stop(int s){ (void)s; running = 0; }
// ...
printf("\033[0m\033[?25h\033[2J\033[H");
return 0;
```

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
