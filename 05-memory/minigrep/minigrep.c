#include <pcre.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <ctype.h>


void file_grep(const char* path, pcre *re) {
    int fd = open(path, O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "FILE ERROR");
        return;
    }

    struct stat st;
    if (fstat(fd, &st) == -1) {
        fprintf(stderr, "FILE ERROR");
        close(fd);
        return;
    }

    char* data = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd ,0);
    if (data == MAP_FAILED) {
        fprintf(stderr, "MMAP ERROR");
        close(fd);
        return;
    }
    close(fd);
    char* start = data;
    char* end = data + st.st_size;
    int l = 1;
    while (start < end) {
        int length;
        char* str = strchr(start, '\n');
        if (str) {
            length = str - start + 1;
        } else {
            length = data + st.st_size - start;
        }

        int ovec[3];
        int line_len = str ? (str - start) : (end - start);
        if (pcre_exec(re, NULL, start, line_len, 0, 0, ovec, 3) >= 0) {
            printf("%s:%d: ", path, l);
            fwrite(start, 1, length, stdout);
        }
        if (str && *str == '\n') {
            start = str + 1;
            l++;
        } else {
            break;
        }
    }

    munmap(data, st.st_size);
}

void dir_grep(const char* dir_path, pcre *re) { 
    DIR *dir = opendir(dir_path);
    if (!dir) {
        fprintf(stderr, "DIR ERROR");
        return;
    }
    struct dirent *enter;
    while ((enter = readdir(dir)) != NULL) {
        if (strcmp(enter->d_name, ".") == 0 || strcmp(enter->d_name, "..") == 0) {
            continue;
        }
        char path[4096];
        if (enter->d_type == DT_DIR) {
            snprintf(path, sizeof(path), "%s/%s", dir_path, enter->d_name);
            dir_grep(path, re);
          } else if (enter->d_type == DT_REG) {
            snprintf(path, sizeof(path), "%s/%s", dir_path, enter->d_name);
            file_grep(path, re);
          }
    }
    closedir(dir);
}


int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "ARGUMENT EROR\n");
        return 1;
    }
    const char* regex = argv[1];
    const char* dir = argv[2];
    const char* pcre_error;
    int pcre_error_offset;
    pcre* re = pcre_compile(regex, 0, &pcre_error, &pcre_error_offset, NULL);
    if (!re) {
        fprintf(stderr, "PCRE ERROR: %s\n", pcre_error);
        return 1;
    }

    dir_grep(dir, re);
    pcre_free(re);
    return 0;
}
