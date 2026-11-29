#include "command.h"

#include "debug.h"
#include "pty.h"
#include "terminal.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

typedef struct {
    Cmd* cmd;
    ti_pty* pty;
} ti_ctx;

static void output_cb(const char* data, size_t len, void* context) {
    ti_ctx* ctx = context;
    Cmd* cmd = ctx->cmd;

    if (cmd->processStdout == TI_DONT_LISTEN ||
        cmd->processStdout == TI_DONT_INTERCEPT) {
        return;  // the pump handles pass-through
    }
    if (cmd->processStdout(cmd, data, (int)len) == 1) {
        ti_write_all(STDOUT_FILENO, data, len);
    }
}

static void input_cb(const char* data, size_t len, void* context) {
    ti_ctx* ctx = context;
    Cmd* cmd = ctx->cmd;

    if (cmd->processStdin == TI_DONT_LISTEN ||
        cmd->processStdin == TI_DONT_INTERCEPT) {
        return;  // the pump handles pass-through
    }
    if (cmd->processStdin(cmd, data, (int)len) == 1) {
        ti_write_all(ctx->pty->master, data, len);
    }
}

void encapsule_cmd(Cmd* cmd) {
    struct termios snap = get_terminal(STDIN_FILENO);
    cmd->term_snap = snap;
    bool is_tty = isatty(STDIN_FILENO) &&
                  (snap.c_iflag || snap.c_oflag || snap.c_lflag || snap.c_cflag);

    int flags = 0;
    if (is_tty) {
        set_raw_terminal(snap, STDIN_FILENO);
        set_nonblockig_input(STDIN_FILENO, &flags);
    }
    unset_buffering(stdout);

    struct winsize win;
    if (ioctl(STDIN_FILENO, TIOCGWINSZ, &win) == -1) {
        memset(&win, 0, sizeof(win));
        win.ws_row = 24;
        win.ws_col = 80;
    }

    ti_pty pty;
    ti_pty_options opts = {.termios = is_tty ? &snap : NULL, .winsize = &win};
    if (ti_pty_open(&pty, &opts) == -1) {
        perror("ti_pty_open");
        exit(EXIT_FAILURE);
    }
    if (ti_pty_spawn(&pty, (char* const*)cmd->command) == -1) {
        perror("ti_pty_spawn");
        ti_pty_close(&pty);
        exit(EXIT_FAILURE);
    }
    cmd->stdin = pty.master;

    if (cmd->onRun != NULL) cmd->onRun(cmd);

    ti_ctx ctx = {cmd, &pty};
    ti_pump_config cfg = {
        .input_fd = (cmd->processStdin == TI_DONT_LISTEN) ? -1 : STDIN_FILENO,
        .output_fd = STDOUT_FILENO,
        .timeout_ms = 10000,
        .forward_input = (cmd->processStdin == TI_DONT_INTERCEPT),
        .forward_output = (cmd->processStdout == TI_DONT_INTERCEPT),
        .on_output = output_cb,
        .on_input = input_cb,
        .context = &ctx,
    };
    ti_pty_pump(&pty, &cfg);

    ti_pty_close(&pty);
    set_buffering(stdout);
    if (is_tty) {
        set_normal_input(STDIN_FILENO, flags);
        set_normal_terminal(&snap, STDIN_FILENO);
    }
}
