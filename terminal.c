#include "terminal.h"
#include "pty.h"

#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

struct termios get_terminal(int fd) {
    struct termios original_t;
    if (tcgetattr(fd, &original_t) == -1) {
        // A zeroed snapshot marks "not a TTY" for callers.
        for (unsigned int i = 0; i < sizeof(original_t); i++) {
            ((char*)&original_t)[i] = 0;
        }
    }
    return original_t;
}

void set_raw_terminal(struct termios original_t, int fd) {
    struct termios raw_t = original_t;

    raw_t.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP
                       | INLCR | IGNCR | ICRNL | IXON);
    raw_t.c_oflag &= ~OPOST;
    raw_t.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
    raw_t.c_cflag &= ~(CSIZE | PARENB);
    raw_t.c_cflag |= CS8;
    raw_t.c_cc[VMIN] = 1;
    raw_t.c_cc[VTIME] = 0;

    tcsetattr(fd, TCSANOW, &raw_t);
}

int set_normal_terminal(struct termios *original_t, int fd) {
    if (original_t == NULL) return -1;
    return tcsetattr(fd, TCSANOW, original_t);
}

int set_nonblockig_input(int fd, int *flags) {
    *flags = fcntl(fd, F_GETFL, 0);
    return fcntl(fd, F_SETFL, *flags | O_NONBLOCK);
}

int set_normal_input(int fd, int flags) {
    return fcntl(fd, F_SETFL, flags);
}

int unset_buffering(FILE* file) {
    return setvbuf(file, NULL, _IONBF, 0);
}

int set_buffering(FILE* file) {
    return setvbuf(file, NULL, _IOLBF, BUFSIZ);
}
