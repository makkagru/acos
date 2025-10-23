#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

bool is_same_file(const char* lhs_path, const char* rhs_path) {
    struct stat stat1, stat2;

    if (lstat(lhs_path, &stat1) != 0 || lstat(rhs_path, &stat2) != 0) {
        return false;
    }
    if (S_ISLNK(stat1.st_mode)) {
        char res[PATH_MAX];
        if (realpath(lhs_path, res) == NULL) {
            return false;
        }
        if (stat(res, &stat1) != 0) {
            return false;
        }
    }
    if (S_ISLNK(stat2.st_mode)) {
        char res[PATH_MAX];
        if (realpath(rhs_path, res) == NULL) {
            return false;
        }
        if (stat(res, &stat2) != 0) {
            return false;
        }
    }
    if (stat1.st_dev == stat2.st_dev && stat1.st_ino == stat2.st_ino) {
        return true;
    }
    return false;
}

int main(int argc, const char* argv[]) {
    if (argc != 3) {
        return 1;
    }
    if (is_same_file(argv[1], argv[2])) {
        printf("yes\n");
    } else {
        printf("no\n");
    }


    return 0;
}
