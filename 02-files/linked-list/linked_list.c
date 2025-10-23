#include "linked_list.h"
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#define NODE_SIZE_BYTES 10


struct ListNode* read_linked_list(const char *filepath) {
    int fd = open(filepath, O_RDONLY);
    if (fd == -1)  {
        exit(1);
    }
    struct ListNode *head = NULL;
    struct ListNode *current = NULL;
    int offset = 0;
    while (offset != -1) {
        if (lseek(fd, offset, SEEK_SET) == -1) {
            close(fd);
            exit(1);
        }
        char buffer[NODE_SIZE_BYTES];
        ssize_t bytes_read = read(fd, buffer, NODE_SIZE_BYTES);
        if (bytes_read != NODE_SIZE_BYTES) {
            close(fd);
            exit(1);
        }

        struct ListNode *new_node =  malloc(sizeof(struct ListNode));
        if (new_node == NULL) {
            close(fd);
            exit(1);
        }
        int next_offset;
        memcpy(&next_offset, buffer, 4);        
        new_node->country_code[0] = buffer[4];
        new_node->country_code[1] = buffer[5];        
        int part_number;
        memcpy(&part_number, buffer + 6, 4);
        
        new_node->part_number = part_number;
        new_node->next = NULL;
        if (head == NULL) {
            head = new_node;
            current = new_node;
        } else {
            current->next = new_node;
            current = new_node;
        }

    offset = next_offset;
    }
    close(fd);
    return head;
}