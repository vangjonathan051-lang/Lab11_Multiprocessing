/**
 * mandelmovie.c
 * Name:       <YOUR NAME>
 * Assignment: CPE 2600 Lab 12 - Multithreading (built on Lab 11 multiprocessing)
 * Section:    <YOUR SECTION>
 *
 * Launches the "mandel" program once per frame (default 50 frames),
 * zooming in toward a point in the Mandelbrot set. At most N child
 * processes run at the same time (N set with -n).
 *
 * Usage: ./mandelmovie -n <procs> [-f frames] [-x xc] [-y yc]
 *                      [-s start_scale] [-e end_scale] [-m max_iter]
 *                      [-W width] [-H height] [-t threads]
 *
 * -n = how many mandel PROCESSES run at once (Lab 11)
 * -t = how many THREADS each mandel process uses (Lab 12)
 *
 * Output files are mandel1.jpg ... mandelN.jpg, which can be
 * stitched together with: ffmpeg -i mandel%d.jpg mandel.mpg
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MANDEL_PATH "./mandel"

static void show_help(void)
{
    printf("Use: mandelmovie -n <procs> [options]\n");
    printf("-n <procs>  Max simultaneous child processes (default=1)\n");
    printf("-f <frames> Number of frames (default=50)\n");
    printf("-x <coord>  X center of zoom (default=-0.743643887037151)\n");
    printf("-y <coord>  Y center of zoom (default=0.131825904205330)\n");
    printf("-s <scale>  Starting scale (default=4)\n");
    printf("-e <scale>  Ending scale (default=0.0001)\n");
    printf("-m <max>    Max iterations per point (default=1000)\n");
    printf("-W <pixels> Image width (default=500)\n");
    printf("-H <pixels> Image height (default=500)\n");
    printf("-t <threads> Threads per mandel process, 1 to 20 (default=1)\n");
    printf("-h          Show this help\n");
}

int main(int argc, char *argv[])
{
    // Defaults: zoom into "seahorse valley"
    int    procs = 1;
    int    frames = 50;
    double xc = -0.743643887037151;
    double yc = 0.131825904205330;
    double start_scale = 4.0;
    double end_scale = 0.0001;
    int    max_iter = 1000;
    int    width = 500;
    int    height = 500;
    int    threads = 1;   // threads each mandel child uses
    int    opt;

    // Parse command line with getopt
    while ((opt = getopt(argc, argv, "n:f:x:y:s:e:m:W:H:t:h")) != -1) {
        switch (opt) {
            case 'n': procs = atoi(optarg);       break;
            case 'f': frames = atoi(optarg);      break;
            case 'x': xc = atof(optarg);          break;
            case 'y': yc = atof(optarg);          break;
            case 's': start_scale = atof(optarg); break;
            case 'e': end_scale = atof(optarg);   break;
            case 'm': max_iter = atoi(optarg);    break;
            case 'W': width = atoi(optarg);       break;
            case 'H': height = atoi(optarg);      break;
            case 't': threads = atoi(optarg);     break;
            case 'h': show_help(); return 0;
            default:  show_help(); return 1;
        }
    }

    if (procs < 1 || frames < 1 || threads < 1 || threads > 20) {
        fprintf(stderr, "mandelmovie: -n and -f must be >= 1, -t must be 1-20\n");
        return 1;
    }

    int running = 0; // number of children currently alive

    for (int i = 1; i <= frames; i++) {
        // If we already have 'procs' children running, block until one
        // finishes so we never exceed the limit.
        while (running >= procs) {
            if (wait(NULL) > 0) {
                running--;
            } else if (errno != EINTR) {
                break;
            }
        }

        // Geometric interpolation gives a smooth, constant-rate zoom.
        double t = (frames > 1) ? (double)(i - 1) / (frames - 1) : 0.0;
        double scale = start_scale * pow(end_scale / start_scale, t);

        // Build argument strings for exec
        char s_x[64], s_y[64], s_s[64], s_m[32], s_W[32], s_H[32], s_t[32], s_o[64];
        snprintf(s_x, sizeof s_x, "%.15f", xc);
        snprintf(s_y, sizeof s_y, "%.15f", yc);
        snprintf(s_s, sizeof s_s, "%.15f", scale);
        snprintf(s_m, sizeof s_m, "%d", max_iter);
        snprintf(s_W, sizeof s_W, "%d", width);
        snprintf(s_H, sizeof s_H, "%d", height);
        snprintf(s_t, sizeof s_t, "%d", threads);
        snprintf(s_o, sizeof s_o, "mandel%d.jpg", i);

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            break; // stop launching, but still wait for existing children
        } else if (pid == 0) {
            // Child: replace this process image with mandel
            execl(MANDEL_PATH, "mandel",
                  "-x", s_x, "-y", s_y, "-s", s_s,
                  "-m", s_m, "-W", s_W, "-H", s_H,
                  "-t", s_t,
                  "-o", s_o, (char *)NULL);
            // Only reached if exec failed
            perror("execl");
            _exit(1);
        }
        running++; // parent: one more child alive
    }

    // Wait for all remaining children before exiting
    while (running > 0) {
        if (wait(NULL) > 0) {
            running--;
        } else if (errno != EINTR) {
            break;
        }
    }

    return 0;
}