#define _GNU_SOURCE

#include <unistd.h>
#include <signal.h>
#include <string.h>


int signl = -1;

void handler(int num) {
    if (signl != -1) {
        ssize_t written_bytes = write(signl, &num, sizeof(int));
        (void)written_bytes;
    }
}

int signalfd() {
    int fds[2];
    if (pipe(fds) < 0) {
        return -1;
    }

    signl = fds[1];

    struct sigaction sa;
    
    memset(&sa, 0, sizeof(sa));

    sa.sa_handler = handler;
    sa.sa_flags = 0; 
    sigemptyset(&sa.sa_mask);

    for (int sig = 1; sig < 32; ++sig) {
        if (sig != SIGKILL && sig != SIGSTOP) {
            sigaction(sig, &sa, NULL);
        }
    }

    return fds[0];
}