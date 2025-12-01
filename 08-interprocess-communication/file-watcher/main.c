#include <linux/limits.h>

#include <unistd.h> 
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct Counter{
    char name[PATH_MAX];
    int counter;
    struct Counter* next;
} Counter;

typedef struct Counters{
    struct Counter* head;
} Counters;

void increment(Counters* counters, char* name, int value) {
    Counter* current = counters->head;
    while (current != NULL) {
        if (strncmp(current->name, name, PATH_MAX) == 0) {
            current->counter += value;
            return;
        }
        current = current->next;
    }
    Counter* new_head = malloc(sizeof(Counter));
    new_head->next = counters->head;
    new_head->counter = value;
    strncpy(new_head->name, name, PATH_MAX - 1);
    counters->head = new_head;
}

void print(Counters* counters) {
    Counter* current = counters->head;
    while (current != NULL) {
        printf("%s:%d\n", current->name, current->counter);
        current = current->next;
    }
}

int main(int argc, char *argv[]) {
    Counters* counters = malloc(sizeof(Counters));
    counters->head = NULL;
    pid_t pid = fork();

    if (pid == 0) {
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        execvp(argv[1], argv + 1);
        exit(1);
    } else {
        int status;
        waitpid(pid, &status, 0);
        int entry = 1; 

        while (1)  {
            ptrace(PTRACE_SYSCALL, pid, NULL, NULL);
            waitpid(pid, &status, 0);

            if (WIFEXITED(status)) {
                break;
            }

            struct user_regs_struct regs;
            ptrace(PTRACE_GETREGS, pid, NULL, &regs);

            if (regs.orig_rax == SYS_write) {
                if (entry == 0) {
                    int fd = regs.rdi;

                        char path[64];
                        char name[PATH_MAX];
                        
                        snprintf(path, sizeof(path), "/proc/%d/fd/%d", pid, fd);

                        if (realpath(path, name) == NULL) {
                            strcpy(name, "EVRIKAA!");
                        }

                        increment(counters, name, regs.rax);
                }
            }
            entry = !entry;
        }
    }

    print(counters);
    return 0;
}
