# terminal_interceptor

C library that wraps a command in a pseudo-terminal and lets the caller
intercept/modify input and output through callbacks. It is the PTY backend used
by KeyExpand.

## Build / test

```sh
make build-lib   # libterminal_interceptor.a
make test        # PTY tests: echo, stdin EOF (no spin), resize, raw/restore
```

## Public API

- `encapsule_cmd(Cmd*)` — high-level callback API (`processStdin`,
  `processStdout`, `onRun`).
- `pty.h` — lower-level POSIX primitives: `ti_pty_open`, `ti_pty_spawn`,
  `ti_pty_pump`, `ti_pty_resize`, `ti_pty_kill`, `ti_pty_close`,
  `ti_write_all`, `ti_tty_raw`, `ti_tty_restore`.

`ti_pty_pump()` uses `poll()` and handles EOF on stdin, EIO/HUP on the master,
EINTR, partial writes and child reaping. `processStdin`/`processStdout` may be
`TI_DONT_INTERCEPT` (pass through) or `TI_DONT_LISTEN` (ignore that stream).

The PTY layer uses `posix_openpt`/`grantpt`/`unlockpt` with `O_CLOEXEC`,
validates `termios`/`TIOCGWINSZ` (fallback 24×80 when stdin is not a TTY) and
uses `_exit()` in child error paths.

## License

GPLv3.
