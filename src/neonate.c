#include "neonate.h"

void neonate(int seconds)
{
    if (access("/proc/loadavg", R_OK) != 0) {
        fprintf(stderr, "neonate requires Linux with /proc mounted\n");
        return;
    }
    if (!isatty(STDIN_FILENO) || seconds <= 0 || seconds > INT_MAX / 1000) {
        fprintf(stderr, "neonate requires a terminal and a valid positive interval\n");
        return;
    }
    struct termios original, raw;
    if (tcgetattr(STDIN_FILENO, &original) < 0) {
        perror("tcgetattr");
        return;
    }
    raw = original;
    raw.c_lflag &= ~(ICANON | ECHO);
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) < 0) {
        perror("tcsetattr");
        return;
    }
    for (;;) {
        FILE *file = fopen("/proc/loadavg", "r");
        int pid;
        if (!file) break;
        int result = fscanf(file, "%*f %*f %*f %*d/%*d %d", &pid);
        fclose(file);
        if (result != 1) break;
        printf("%d\n", pid);
        struct pollfd input = {STDIN_FILENO, POLLIN, 0};
        struct timespec start, now;
        clock_gettime(CLOCK_MONOTONIC, &start);
        int remaining = seconds * 1000;
        while (remaining > 0) {
            int ready = poll(&input, 1, remaining);
            if (ready < 0 || input.revents & (POLLHUP | POLLERR | POLLNVAL))
                goto restore;
            if (ready == 0) break;
            char key;
            if (read(STDIN_FILENO, &key, 1) == 1 && key == 'x')
                goto restore;
            clock_gettime(CLOCK_MONOTONIC, &now);
            long elapsed = (now.tv_sec - start.tv_sec) * 1000 +
                           (now.tv_nsec - start.tv_nsec) / 1000000;
            remaining = seconds * 1000 - (int)elapsed;
        }
    }
restore:
    tcsetattr(STDIN_FILENO, TCSANOW, &original);
    CtrlCflag = CtrlZflag = 0;
}
