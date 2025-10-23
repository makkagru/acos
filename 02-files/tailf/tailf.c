#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>

#define BUFFER_SIZE 1024

int main(int argc, char *argv[]) {
    if (argc != 2) {
        return 1;
    }

    const char *name = argv[1];
    int fd = open(name, O_RDONLY);

    if (fd == -1) {
        return 1;
    }

    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer, BUFFER_SIZE)) > 0) {
        if (write(STDOUT_FILENO, buffer, bytes_read) == -1) {
            close(fd);
            return 1;
        }
    }
    off_t pos = lseek(fd, 0, SEEK_END);
    if (pos == -1) {
        close(fd);
        return 1;
    }

    while (1) {
        bytes_read = read(fd, buffer, BUFFER_SIZE);
        if (bytes_read > 0) {
            if (write(STDOUT_FILENO, buffer, bytes_read) == -1) {
                close(fd);
                return 1;
            }
        } else if (bytes_read == 0) {
            usleep(1000);
        } else {
            close(fd);
            return 1;
        }
    }

    close(fd);
    return 0;
}
