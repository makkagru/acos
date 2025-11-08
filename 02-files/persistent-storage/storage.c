#include "storage.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>

static char* str_dup(const char* s) {
    char* p = malloc(strlen(s) + 1);
    if (!p) {
        return NULL;
    }
    memcpy(p, s, strlen(s) + 1);
    return p;
}

static int key_path(const storage_t* storage, const char* key, char* out_path, int create_dirs) {
    size_t keylen = strlen(key);
    if (snprintf(out_path, PATH_MAX, "%s", storage->root_path) >= PATH_MAX) {
        return -1;
    }

    size_t bloks = keylen /SUBDIR_NAME_SIZE;
    size_t rem = keylen % SUBDIR_NAME_SIZE;
    for (size_t i = 0; i <  bloks; ++i) {
        char part[SUBDIR_NAME_SIZE + 1];
        memcpy(part, key + i * SUBDIR_NAME_SIZE, SUBDIR_NAME_SIZE);
        part[SUBDIR_NAME_SIZE] = '\0';

        size_t cur_len = strlen(out_path);
        if (cur_len + strlen(part) + 2 >= PATH_MAX) {
            return -1;
        }
        strcat(out_path, "/");
        strcat(out_path, part);
        if (create_dirs) {
            struct stat st;
            if (stat(out_path, &st) != 0) {
                if (mkdir(out_path, 0755) != 0) {
                    return -1;
                }
            }
        }
    }

    const char* name;
    char buff[SUBDIR_NAME_SIZE + 4];
    if (rem > 0) {
        if (rem >= sizeof(buff)) return -1;
        memcpy(buff, key + bloks * SUBDIR_NAME_SIZE, rem);
        buff[rem] = '\0';
        name = buff;
    } else  {
        name = "@";
    }
    size_t lengt = strlen(out_path) + 1 + strlen(name) + 1;
    if (lengt >= PATH_MAX) return -1;
    strcat(out_path, "/");
    strcat(out_path, name);

    return 0;
}

void storage_init(storage_t* storage, const char* root_path) {
    storage->root_path = str_dup(root_path);
    if (!storage->root_path) {
        return;
    } else {
        struct stat st;
        if (stat(storage->root_path, &st) != 0) {
            mkdir(storage->root_path, 0755);
        }
    }
}

void storage_destroy(storage_t* storage) {
    if (storage->root_path) {
        free(storage->root_path);
        storage->root_path = NULL;
    }
}

static ssize_t lines(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) {
        return -1;
    }
    ssize_t lines_count = 0;
    char buf[4096];
    while (fgets(buf, sizeof(buf), f)) {
        ++lines_count;
    }
    fclose(f);
    return lines_count;
}

static version_t get_ver(const char* path, version_t version, returned_value_t returned_value) {
    FILE* f = fopen(path, "r");
    if (!f) {
        return 0;
    }
    char line[MAX_VALUE_SIZE + 1024];
    version_t cur = 0;
    version_t found = 0;
    while (fgets(line, sizeof(line), f)) {
        ++cur;
        if (cur == version) {
            size_t length = strlen(line);
            if (length && line[length - 1] == '\n') line[length - 1] = '\0';
            strncpy(returned_value, line, MAX_VALUE_SIZE - 1);
            returned_value[MAX_VALUE_SIZE - 1] = '\0';
            found = cur;
            break;
        }
    }
    fclose(f);
    return found;
}

version_t storage_set(storage_t* storage, storage_key_t key, storage_value_t value) {
    char path[PATH_MAX];
    if (key_path(storage, key, path, 1) != 0)  {
        return 0;
    }
    FILE* f = fopen(path, "a");
    if (!f) {
        return 0;
     }
    if (fprintf(f, "%s\n", value) < 0) {
        fclose(f);
        return 0;
    }
    fclose(f);

    ssize_t lines_count = lines(path);
    return (version_t)lines_count;
}

version_t storage_get(storage_t* storage, storage_key_t key, returned_value_t returned_value) {
    
    char path[PATH_MAX];
    if (key_path(storage, key, path, 0) != 0) {
        return 0;
    }

    struct stat st;
    if (stat(path, &st) != 0) {
        return 0;
    }

    ssize_t lines_count = lines(path);
    version_t ver = (version_t)lines_count;
    version_t got = get_ver(path, ver, returned_value);
    if (got == ver) {
        return ver;
    }
    return 0;
}

version_t storage_get_by_version(storage_t* storage, storage_key_t key, version_t version, returned_value_t returned_value) {
    char path[PATH_MAX];
    if (key_path(storage, key, path, 0) != 0) {
        return 0;
    }
    struct stat st;
    if (stat(path, &st) != 0) {
        return 0;
    }
    version_t got = get_ver(path, version, returned_value);
    return got;
}
