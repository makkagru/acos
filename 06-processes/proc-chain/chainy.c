#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

enum {
    MAX_ARGS_COUNT = 256,
    MAX_CHAIN_LINKS_COUNT = 256
};

typedef struct {
    char* command;
    uint64_t argc;
    char* argv[MAX_ARGS_COUNT];
} chain_link_t;

typedef struct {
    uint64_t chain_links_count;
    chain_link_t chain_links[MAX_CHAIN_LINKS_COUNT];
} chain_t;

void create_chain(char* command, chain_t* chain) {
    char* tmp = NULL;
    char* start = strtok_r(command, "|", &tmp);
    while (start != NULL && chain->chain_links_count < MAX_CHAIN_LINKS_COUNT)  {
        chain_link_t* link = &chain->chain_links[chain->chain_links_count];
        while (*start == ' ') {
            start++;
        }
        char* end = start + strlen(start) - 1;
        while (end > start && *end == ' ') {
            *end = '\0';
            end--;
        }
        link->command = strdup(start);
        char* arg_saveptr = NULL;
        char* arg_token = strtok_r(link->command, " ", &arg_saveptr);
        while (arg_token != NULL && link->argc < MAX_ARGS_COUNT) {
            link->argv[link->argc] = arg_token;
            link->argc++;
            arg_token = strtok_r(NULL, " ", &arg_saveptr);
        }
        link->argv[link->argc] = NULL;
        chain->chain_links_count++;
        start = strtok_r(NULL, "|", &tmp);
    }
}

void run_chain(chain_t* chain) {
    if  (chain->chain_links_count == 1) {
        pid_t pid = fork();
        if (pid == 0) {
            execvp(chain->chain_links[0].argv[0], chain->chain_links[0].argv);
            exit(1);
        } else if (pid > 0) {
            waitpid(pid, NULL, 0);
        }
        return;
    }
    int pipes[MAX_CHAIN_LINKS_COUNT - 1][2];
    pid_t pids[MAX_CHAIN_LINKS_COUNT];
    for (uint64_t i = 0; i < chain->chain_links_count - 1; i++) {
        if (pipe(pipes[i]) == -1) {
            exit(1);
        }
    }    
    for (uint64_t i = 0; i < chain->chain_links_count; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            if (i > 0) {
                dup2(pipes[i - 1][0], STDIN_FILENO);
                close(pipes[i - 1][0]);
                close(pipes[i - 1][1]);
            }
            if (i < chain->chain_links_count - 1) {
                dup2(pipes[i][1], STDOUT_FILENO);
                close(pipes[i][0]);
                close(pipes[i][1]);
            }
            for (uint64_t j = 0; j < chain->chain_links_count - 1; j++) {
                if (j != i - 1 && j != i) {
                    close(pipes[j][0]);
                    close(pipes[j][1]);
                }
            }
            execvp(chain->chain_links[i].argv[0], chain->chain_links[i].argv);
            exit(1);
        }
    }
    for (uint64_t i = 0; i < chain->chain_links_count - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}

void free_chain(chain_t* chain) {
    for (uint64_t i = 0; i < chain->chain_links_count; i++) {
        if (chain->chain_links[i].command != NULL) {
            free(chain->chain_links[i].command);
        }
    }
}

int main(int argc, char* argv[]) {  
    chain_t chain;
    create_chain(argv[1], &chain);
    run_chain(&chain);
    free_chain(&chain);
    return 0;
}
