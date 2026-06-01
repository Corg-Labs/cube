/* cube.c - Spinning 3D wireframe cube rendered as ASCII.
 * Build: gcc cube.c -o cube -lm */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#define W 80
#define H 40

static volatile int running = 1;
static void stop(int s){ (void)s; running = 0; }

static char screen[H][W];

static void plot(double x, double y){
    int sx = (int)(x + W/2.0);
    int sy = (int)(y + H/2.0);
    if (sx >= 0 && sx < W && sy >= 0 && sy < H) screen[sy][sx] = '#';
}

/* draw a line in screen space */
static void line(double x0,double y0,double x1,double y1){
    double dx = x1-x0, dy = y1-y0;
    double steps = fmax(fabs(dx), fabs(dy));
    if (steps < 1) steps = 1;
    for (int i = 0; i <= steps; i++){
        double t = i/steps;
        plot(x0+dx*t, y0+dy*t);
    }
}

int main(void){
    signal(SIGINT, stop);
    double v[8][3] = {
        {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
        {-1,-1, 1},{1,-1, 1},{1,1, 1},{-1,1, 1}};
    int e[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
    double a = 0;
    printf("\033[2J\033[?25l");
    while (running){
        memset(screen, ' ', sizeof(screen));
        double p[8][2];
        for (int i = 0; i < 8; i++){
            double x = v[i][0], y = v[i][1], z = v[i][2];
            double xz =  x*cos(a) - z*sin(a);  /* rotate Y */
            double zz =  x*sin(a) + z*cos(a);
            double yz =  y*cos(a*0.7) - zz*sin(a*0.7); /* rotate X */
            zz =         y*sin(a*0.7) + zz*cos(a*0.7);
            double d = 4.0;
            double f = d / (d + zz);
            p[i][0] = xz * f * 18.0;
            p[i][1] = yz * f * 18.0;
        }
        for (int i = 0; i < 12; i++)
            line(p[e[i][0]][0], p[e[i][0]][1], p[e[i][1]][0], p[e[i][1]][1]);
        printf("\033[H");
        for (int yy = 0; yy < H; yy++){ fwrite(screen[yy], 1, W, stdout); putchar('\n'); }
        fflush(stdout);
        a += 0.05;
        usleep(40000);
    }
    printf("\033[0m\033[?25h\033[2J\033[H");
    return 0;
}
