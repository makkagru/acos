#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include "linked_list.h"


struct ListNode* read_linked_list(const char *filepath) {
    int fd = open(filepath, O_RDONLY);
    if (fd == -1) {
        return NULL;
    }
    struct stat st;
    if (fstat(fd, &st) == -1) {
        close(fd);
        return NULL;
    }

    void* mapped = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (mapped == MAP_FAILED) {
        close(fd);
        return NULL;
    }
    close(fd);
    off_t offset = 0;
    struct ListNode* head = NULL;
    struct ListNode* tail = NULL;
    while (offset != -1)  {
        if (offset + 10 > st.st_size) {
            return NULL;
        }
        char* data = (char*)mapped + offset;
        int32_t next_offset = *(int32_t*)data;
        char next_county_code[2] = {data[4], data[5]};
        int32_t next_part_number = *(int32_t*)(data + 6);
        struct ListNode* new_node = malloc(sizeof(struct ListNode));
        if (!new_node) {
            return NULL;
        }

        new_node->next = NULL;
        memcpy(new_node->country_code, next_county_code, 2);
        new_node->part_number = next_part_number;
        if (!head) {
            head = tail = new_node;
        } else {
            tail->next = new_node;
            tail = new_node;
        }
        offset = next_offset;
    }
    munmap(mapped, st.st_size);
    return head;

}
