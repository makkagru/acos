#include <errno.h>
#include <dirent.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int Remove(const char *path, int recurs);

static int RemoveDirectory(const char *path, int recurs) {
  DIR *directory = opendir(path);
  if (directory == NULL) {
    return -1;
  }
  
  int status = 0;
  struct dirent *entre = NULL;
  
  while ((entre = readdir(directory)) != NULL) {
    if (strcmp(entre->d_name, ".") == 0 || strcmp(entre->d_name, "..") == 0) {
      continue;
    }
    
    size_t path_len = strlen(path);
    size_t entre_len = strlen(entre->d_name);
    size_t child_len = path_len + 1 + entre_len + 1;
    char *child_path = malloc(child_len);
    
    if (child_path == NULL) {
      status = -1;
      break;
    }
    
    int written = snprintf(child_path, child_len, "%s/%s", path, entre->d_name);
    if (written >= child_len) {
      free(child_path);
      status = -1;
      break;
    }
    
    if (Remove(child_path, recurs) != 0) {
      status = -1;
    }
    free(child_path);
  }

  closedir(directory);
  
  if (status == 0 && rmdir(path) != 0) {
    return -1;
  }
  
  return status;
}

static int Remove(const char *path, int recurs) {
  struct stat info;
  if (lstat(path, &info) != 0) {
    return -1;
  }
  
  if (S_ISDIR(info.st_mode)) {
    if (!recurs) {
      errno = EISDIR;
      return -1;
    }
    return RemoveDirectory(path, recurs);
  }

  if (unlink(path) != 0) {
    return -1;
  }

  return 0;
}

int main(int argc, char *argv[]) {
  int recurs = 0;
  int option = 0;

  while ((option = getopt(argc, argv, "r")) != -1) {
    switch (option) {
      case 'r':
        recurs = 1;
        break;
      default:
        return 1;
    }
  }
  
  if (optind >= argc) {
    return 1;
  }
  
  int exit_code = 0;
  for (int i = optind; i < argc; ++i) {
    if (Remove(argv[i], recurs) != 0) {
      exit_code = 1;
    }
  }
  
  return exit_code;
}