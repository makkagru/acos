#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int MkdirParet(const char *path, mode_t mode, int mode_name) {
    char tmp[PATH_MAX];
    strncpy(tmp, path, sizeof(tmp));
    tmp[sizeof(tmp) - 1] = '\0';

    mode_t create_mode = mode_name ? 0777 : mode;
    char *curr = tmp + 1;
    int created = 0;

    for (; *curr; curr++) {
        if (*curr == '/') {
            *curr = '\0';
            if (mkdir(tmp, create_mode) && errno != EEXIST) {
                return 1;
            }
            *curr = '/';
        }
    }

    if (mkdir(tmp, create_mode) == 0) {
        created = 1;
    } 
    if (mode_name && created && chmod(tmp, mode) != 0) {
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
  int parent = 0;
  int mode_name = 0;
  mode_t mode = 0777;

  int index = 1;
  while (index < argc) {
    char *curr_arg = argv[index];
    if (curr_arg[0] != '-' || curr_arg[1] == '\0') {
      break;
    }
    if (strcmp(curr_arg, "-p") == 0) {
      parent = 1;
      index++;
      continue;
    }

    if (strncmp(curr_arg, "--mode=", 7) == 0) {
      mode = (mode_t)strtol(curr_arg + 7, NULL, 8);
      mode_name = 1;
      index++;
      continue;
    }
    return 1;
  }

  if (index >= argc) {
    return 1;
  }

  int exit_code = 0;
  for (int i = index; i < argc; ++i) {
    const char *target = argv[i];
    int result = parent ? MkdirParet(target, mode, mode_name)
                        : mkdir(argv[i], mode);
    if (result != 0) {
      exit_code = 1;
    }
  }

  return exit_code;
}