#ifndef TI_PTY_H
#define TI_PTY_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>
#include <termios.h>

typedef struct {
    int master;
    int slave;
    pid_t child;
    bool input_closed;
    bool output_closed;
} ti_pty;

typedef struct {
    const struct termios* termios; /* NULL: inherit when stdin is a TTY */
    const struct winsize* winsize; /* NULL: inherit, else 24x80 */
    bool raw_slave;
} ti_pty_options;

#define TI_PUMP_ERROR (-1)

typedef struct {
    int input_fd;
    int output_fd;
    int timeout_ms;
    bool forward_input;  /* write raw input to the master before on_input */
    bool forward_output; /* write child output to output_fd before on_output */
    void (*on_output)(const char* data, size_t len, void* ctx);
    void (*on_input)(const char* data, size_t len, void* ctx);
    void* context;
} ti_pump_config;

int ti_pty_open(ti_pty* pty, const ti_pty_options* opts);
int ti_pty_spawn(ti_pty* pty, char* const argv[]);
int ti_pty_pump(ti_pty* pty, const ti_pump_config* cfg);
int ti_pty_resize(ti_pty* pty, const struct winsize* win);
void ti_pty_kill(ti_pty* pty);
void ti_pty_close(ti_pty* pty);

ssize_t ti_write_all(int fd, const void* data, size_t len);
int ti_tty_raw(int fd, struct termios* saved);
int ti_tty_restore(int fd, const struct termios* saved);

#endif
