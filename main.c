
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <signal.h>

#define WIDTH  40
#define HEIGHT 20
#define PI 3.14159265358979323846

volatile sig_atomic_t running = 1;

void stop_animation(int sig) {
    (void)sig;
    running = 0;
}

int main(void) {
    FILE *file = fopen("logo.txt", "r");

    if (!file) {
        perror("Could not open logo.txt");
        return 1;
    }

    char logo[HEIGHT][WIDTH + 1] = {{0}};
    int rows = 0;
    int cols = 0;
    char line[WIDTH + 2];

    while (rows < HEIGHT && fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = '\0';

        int len = strlen(line);
        if (len > WIDTH) len = WIDTH;

        memcpy(logo[rows], line, len);
        logo[rows][len] = '\0';

        if (len > cols) cols = len;
        rows++;
    }

    fclose(file);

    if (rows == 0 || cols == 0) {
        fprintf(stderr, "Logo is empty.\n");
        return 1;
    }

    signal(SIGINT, stop_animation);
    signal(SIGTERM, stop_animation);

    double angle = 0.0;

    printf("\033[2J\033[?25l");

    while (running) {
        char canvas[HEIGHT][WIDTH + 1];

        for (int y = 0; y < HEIGHT; y++) {
            memset(canvas[y], ' ', WIDTH);
            canvas[y][WIDTH] = '\0';
        }

        double cx = (cols - 1) / 2.0;
        double cy = (rows - 1) / 2.0;

        double rad = angle * PI / 180.0;

        double c = cos(rad);
        double s = sin(rad);

        for (int y = 0; y < rows; y++) {
            for (int x = 0; x < cols; x++) {
                char ch = logo[y][x];

                if (ch == ' ')
                    continue;

                double dx = x - cx;
                double dy = y - cy;

                // Compensate for terminal character proportions.
                double px = dx * 2.0;
                double py = dy;

                double rx = px * c - py * s;
                double ry = px * s + py * c;

                int nx = (int)round(rx / 2.0 + WIDTH / 2.0);
                int ny = (int)round(ry + HEIGHT / 2.0);

                if (nx >= 0 && nx < WIDTH &&
                    ny >= 0 && ny < HEIGHT) {
                    canvas[ny][nx] = ch;
                }
            }
        }

        printf("\033[H");

        printf("\033[1;35m");
        printf("       SPINFETCH\n\n");
        printf("\033[0m");

        for (int y = 0; y < HEIGHT; y++) {
            printf("\033[1;92m%s\033[0m\n", canvas[y]);
        }

        printf("\n\033[1;35mRotation: %6.1f degrees\033[0m\n",
               angle);

        fflush(stdout);

        angle += 5.0;
        if (angle >= 360.0)
            angle -= 360.0;

        usleep(50000);
    }

    printf("\033[?25h\n");
    return 0;
}
