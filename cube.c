/*
 * cube.c - Spinning 3-D cube with filled faces (SDL2)
 *
 * Eight vertices rotated around Y and X axes, projected with
 * perspective divide, then drawn as filled, sorted faces via
 * the painter's algorithm.  Edge wireframe overlaid in white.
 *
 * Build:
 *   gcc cube.c -o cube -lm $(sdl2-config --cflags --libs)
 * Run:
 *   ./cube
 *
 * Controls:
 *   ESC or Q  - quit
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <signal.h>
#include <SDL.h>

#define WIN_W  960
#define WIN_H  640
#define FOV    180.0

static volatile int running = 1;
static void handle_sigint(int s) { (void)s; running = 0; }

static SDL_Surface *surf;
static SDL_PixelFormat *fmt;
static int pitch;

static void fill_tri(Uint32 *pixels, int x0, int y0,
                     int x1, int y1, int x2, int y2, Uint32 color)
{
    int minX = fmin(fmin(x0, x1), x2);
    int maxX = fmax(fmax(x0, x1), x2);
    int minY = fmin(fmin(y0, y1), y2);
    int maxY = fmax(fmax(y0, y1), y2);
    if (minX < 0) minX = 0;
    if (maxX >= WIN_W) maxX = WIN_W - 1;
    if (minY < 0) minY = 0;
    if (maxY >= WIN_H) maxY = WIN_H - 1;

    double denom = (double)((y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2));
    if (fabs(denom) < 1e-12) return;
    denom = 1.0 / denom;

    for (int y = minY; y <= maxY; y++) {
        Uint32 *row = &pixels[y * pitch];
        for (int x = minX; x <= maxX; x++) {
            double w0 = ((y1 - y2) * (x - x2) + (x2 - x1) * (y - y2)) * denom;
            double w1 = ((y2 - y0) * (x - x2) + (x0 - x2) * (y - y2)) * denom;
            double w2 = 1.0 - w0 - w1;
            if (w0 >= -0.001 && w1 >= -0.001 && w2 >= -0.001)
                row[x] = color;
        }
    }
}

static void draw_line(Uint32 *pixels, int x0, int y0, int x1, int y1, Uint32 color)
{
    int dx = x1 - x0, dy = y1 - y0;
    int steps = (int)(fmax(abs(dx), abs(dy)));
    if (steps < 1) steps = 1;
    for (int i = 0; i <= steps; i++) {
        int x = x0 + dx * i / steps;
        int y = y0 + dy * i / steps;
        if (x >= 0 && x < WIN_W && y >= 0 && y < WIN_H)
            pixels[y * pitch + x] = color;
    }
}

int main(void)
{
    signal(SIGINT, handle_sigint);

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow(
        "Spinning Cube",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIN_W, WIN_H, SDL_WINDOW_SHOWN);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    surf = SDL_GetWindowSurface(win);
    fmt = surf->format;
    pitch = surf->pitch / 4;

    double v[8][3] = {
        {-1,-1,-1}, { 1,-1,-1}, { 1, 1,-1}, {-1, 1,-1},
        {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1},
    };

    int faces[6][4] = {
        {0,1,2,3},  /* back   (z = -1) */
        {4,5,6,7},  /* front  (z = +1) */
        {0,1,5,4},  /* bottom (y = -1) */
        {2,3,7,6},  /* top    (y = +1) */
        {1,2,6,5},  /* right  (x = +1) */
        {0,3,7,4},  /* left   (x = -1) */
    };

    int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0},
        {4,5},{5,6},{6,7},{7,4},
        {0,4},{1,5},{2,6},{3,7},
    };

    Uint32 face_col[6] = {
        SDL_MapRGB(fmt, 200, 60,  60),   /* back  — red     */
        SDL_MapRGB(fmt, 60,  60,  200),  /* front — blue    */
        SDL_MapRGB(fmt, 60,  200, 60),   /* bot.  — green   */
        SDL_MapRGB(fmt, 200, 200, 60),   /* top   — yellow  */
        SDL_MapRGB(fmt, 60,  200, 200),  /* right — cyan    */
        SDL_MapRGB(fmt, 200, 60,  200),  /* left  — magenta */
    };
    Uint32 col_edge = SDL_MapRGB(fmt, 230, 230, 240);
    Uint32 col_bg   = SDL_MapRGB(fmt, 10,  10,  20);

    double a = 0;

    while (running) {
        Uint32 frame_start = SDL_GetTicks();

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
            if (ev.type == SDL_KEYDOWN &&
                (ev.key.keysym.sym == SDLK_ESCAPE ||
                 ev.key.keysym.sym == SDLK_q))
                running = 0;
        }

        /* Rotate vertices */
        double rz[8];  /* rotated z for depth sorting */
        double p[8][2]; /* projected 2-D positions */

        for (int i = 0; i < 8; i++) {
            double x = v[i][0], y = v[i][1], z = v[i][2];
            double xz =  x * cos(a) - z * sin(a);
            double zz =  x * sin(a) + z * cos(a);
            double yz =  y * cos(a * 0.7) - zz * sin(a * 0.7);
            zz         =  y * sin(a * 0.7) + zz * cos(a * 0.7);

            rz[i] = zz;
            double f = 4.0 / (4.0 + zz);
            p[i][0] = xz * f * FOV + WIN_W / 2.0;
            p[i][1] = yz * f * FOV + WIN_H / 2.0;
        }

        /* Sort faces by avg z (painter's algorithm) */
        int order[6] = {0, 1, 2, 3, 4, 5};
        double avg_z[6];
        for (int i = 0; i < 6; i++) {
            avg_z[i] = 0;
            for (int j = 0; j < 4; j++)
                avg_z[i] += rz[faces[i][j]];
            avg_z[i] /= 4.0;
        }
        for (int i = 0; i < 6; i++)
            for (int j = i + 1; j < 6; j++)
                if (avg_z[order[j]] > avg_z[order[i]]) {
                    int t = order[i]; order[i] = order[j]; order[j] = t;
                }

        if (SDL_MUSTLOCK(surf))
            SDL_LockSurface(surf);

        Uint32 *pixels = (Uint32 *)surf->pixels;

        /* Clear */
        for (int y = 0; y < WIN_H; y++) {
            Uint32 *row = &pixels[y * pitch];
            for (int x = 0; x < WIN_W; x++) row[x] = col_bg;
        }

        /* Draw filled faces (back to front) */
        for (int fi = 0; fi < 6; fi++) {
            int i = order[fi];
            int f0 = faces[i][0], f1 = faces[i][1];
            int f2 = faces[i][2], f3 = faces[i][3];
            fill_tri(pixels,
                (int)p[f0][0], (int)p[f0][1],
                (int)p[f1][0], (int)p[f1][1],
                (int)p[f2][0], (int)p[f2][1],
                face_col[i]);
            fill_tri(pixels,
                (int)p[f0][0], (int)p[f0][1],
                (int)p[f2][0], (int)p[f2][1],
                (int)p[f3][0], (int)p[f3][1],
                face_col[i]);
        }

        /* Draw wireframe edges */
        for (int i = 0; i < 12; i++) {
            int e0 = edges[i][0], e1 = edges[i][1];
            draw_line(pixels,
                (int)p[e0][0], (int)p[e0][1],
                (int)p[e1][0], (int)p[e1][1],
                col_edge);
        }

        if (SDL_MUSTLOCK(surf))
            SDL_UnlockSurface(surf);

        SDL_UpdateWindowSurface(win);

        a += 0.05;

        Uint32 elapsed = SDL_GetTicks() - frame_start;
        if (elapsed < 25)
            SDL_Delay(25 - elapsed);
    }

    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
