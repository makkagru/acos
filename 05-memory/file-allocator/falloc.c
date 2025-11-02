#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include "falloc.h"

void falloc_init(file_allocator_t* allocator, const char* filepath, uint64_t allowed_page_count) {
    allocator->fd = open(filepath, O_RDWR | O_CREAT, 0644);
    if (allocator->fd == -1) {
        return;
    }

    uint64_t size = PAGE_MASK_SIZE * sizeof(uint64_t) + allowed_page_count * PAGE_SIZE;
    int res = ftruncate(allocator->fd, size);
    if (res == -1) {
        close(allocator->fd);
        return;
    }

    void* addr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, allocator->fd, 0);
    if (addr == MAP_FAILED) {
        close(allocator->fd);
        return;
    }
    allocator->base_addr = addr + PAGE_MASK_SIZE * sizeof(uint64_t);
    allocator->page_mask = (uint64_t*)addr;
    allocator->allowed_page_count = allowed_page_count;

    allocator->curr_page_count = 0;

    for (uint64_t i = 0; i < allowed_page_count; ++i) {
        uint64_t word = i / 64;
        uint64_t bit = i % 64;
        if (allocator->page_mask[word] & (1ULL << bit)) {
            allocator->curr_page_count++;
        }
    }
}

void falloc_destroy(file_allocator_t* allocator) {
    munmap(allocator->base_addr, (allocator->allowed_page_count - 1) * PAGE_SIZE);
    close(allocator->fd);
    allocator->base_addr = NULL;
    allocator->page_mask = NULL;
    allocator->curr_page_count = 0;
}

void* falloc_acquire_page(file_allocator_t* allocator) {
    for (uint64_t i = 0; i < allocator->allowed_page_count; ++i) {
        uint64_t word = i / 64;
        uint64_t bit = i % 64;
        if (!(allocator->page_mask[word] & (1ULL << bit))) {
            allocator->page_mask[word] |= 1ULL << bit;
            allocator->curr_page_count++;
            return allocator->base_addr + i * PAGE_SIZE;
        }
    }
    return NULL;
}

void falloc_release_page(file_allocator_t* allocator, void** addr) {
    char* start = allocator->base_addr;
    char* end = allocator->base_addr + allocator->allowed_page_count * PAGE_SIZE;
    if (*addr < (void*)start || *addr >= (void*)end) {
        return;
    }

    uint64_t offset = (char*)(*addr) - start;
    uint64_t page = offset / PAGE_SIZE;
    uint64_t word = page / 64;
    uint64_t bit = page % 64;
    allocator->page_mask[word] &= ~(1ULL << bit);
    allocator->curr_page_count--;
    *addr = NULL;
}
