#include "lca.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

pid_t get_parent(pid_t pid) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        return -1;
    }
    
    pid_t ppid = -1;
    pid_t pidd;
    char proc_name[256];
    char proc_state;
    int res = fscanf(f, "%d %s %c %d", &pidd, proc_name, &proc_state, &ppid);
    fclose(f);
    return ppid;
}

pid_t find_lca(pid_t x, pid_t y) {
    pid_t path_x[MAX_TREE_DEPTH];
    pid_t path_y[MAX_TREE_DEPTH];
    int len_x = 0;
    int len_y = 0;
    
    pid_t curr = x;
    while (curr > 0 && len_x < MAX_TREE_DEPTH) {
        path_x[len_x] = curr;
        len_x++;
        curr = get_parent(curr);
        if (curr <= 0) break;
    }    
    curr = y;
    while (curr > 0 && len_y < MAX_TREE_DEPTH) {
        path_y[len_y] = curr;
        len_y++;
        curr = get_parent(curr);
        if (curr <= 0) break;
    }    
    for (int i = 0; i < len_x; i++) {
        for (int j = 0; j < len_y; j++) {
            if (path_x[i] == path_y[j]) {
                return path_x[i];
            }
        }
    }
}
