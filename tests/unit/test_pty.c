#define _GNU_SOURCE

#include "../../pty.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static char collected[4096];
static size_t collected_len;

static void collect_output(const char* data, size_t len, void* ctx) {
    (void)ctx;
    if (collected_len + len < sizeof(collected)) {
        memcpy(collected + collected_len, data, len);
        collected_len += len;
    }
}

static void test_echo(void) {
    ti_pty pty;
    assert(ti_pty_open(&pty, NULL) == 0);

    char* argv[] = {"echo", "hello", NULL};
    assert(ti_pty_spawn(&pty, argv) == 0);

    int input = open("/dev/null", O_RDONLY);
    int sink = open("/dev/null", O_WRONLY);
    assert(input >= 0 && sink >= 0);

    collected_len = 0;
    ti_pump_config cfg = {
        .input_fd = input,
        .output_fd = sink,
        .timeout_ms = 100,
        .on_output = collect_output,
    };
    assert(ti_pty_pump(&pty, &cfg) == 0);
    assert(strstr(collected, "hello") != NULL);

    close(input);
    close(sink);
    ti_pty_close(&pty);
    puts("echo OK");
}

static double children_cpu(void) {
    struct rusage usage;
    getrusage(RUSAGE_CHILDREN, &usage);
    return (double)usage.ru_utime.tv_sec + (double)usage.ru_utime.tv_usec / 1e6 +
           (double)usage.ru_stime.tv_sec + (double)usage.ru_stime.tv_usec / 1e6;
}

static void test_stdin_eof_does_not_spin(void) {
    ti_pty pty;
    assert(ti_pty_open(&pty, NULL) == 0);

    char* argv[] = {"sleep", "1", NULL};
    assert(ti_pty_spawn(&pty, argv) == 0);

    int input = open("/dev/null", O_RDONLY);
    int sink = open("/dev/null", O_WRONLY);
    assert(input >= 0 && sink >= 0);

    double before = children_cpu();
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    ti_pump_config cfg = {.input_fd = input, .output_fd = sink, .timeout_ms = 100};
    assert(ti_pty_pump(&pty, &cfg) == 0);

    clock_gettime(CLOCK_MONOTONIC, &end);
    double wall = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    double cpu = children_cpu() - before;

    assert(wall >= 0.9 && wall < 2.0);
    assert(cpu < 0.5);  // EOF must not turn the loop into a busy spin

    close(input);
    close(sink);
    ti_pty_close(&pty);
    printf("EOF OK (wall %.2fs, child cpu %.3fs)\n", wall, cpu);
}

static void test_resize(void) {
    ti_pty pty;
    assert(ti_pty_open(&pty, NULL) == 0);

    struct winsize wanted = {.ws_row = 40, .ws_col = 120};
    assert(ti_pty_resize(&pty, &wanted) == 0);

    struct winsize got;
    assert(ioctl(pty.master, TIOCGWINSZ, &got) == 0);
    assert(got.ws_row == 40 && got.ws_col == 120);

    ti_pty_close(&pty);
    puts("resize OK");
}

static void test_raw_restore(void) {
    ti_pty pty;
    assert(ti_pty_open(&pty, NULL) == 0);

    struct termios saved;
    assert(ti_tty_raw(pty.slave, &saved) == 0);

    struct termios current;
    assert(tcgetattr(pty.slave, &current) == 0);
    assert(!(current.c_lflag & ICANON));

    assert(ti_tty_restore(pty.slave, &saved) == 0);
    assert(tcgetattr(pty.slave, &current) == 0);
    assert(current.c_lflag & ICANON);

    ti_pty_close(&pty);
    puts("raw/restore OK");
}

int main(void) {
    test_echo();
    test_stdin_eof_does_not_spin();
    test_resize();
    test_raw_restore();
    puts("pty OK");
    return 0;
}
