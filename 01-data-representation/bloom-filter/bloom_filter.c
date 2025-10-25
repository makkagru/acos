#include <stdlib.h>
#include <stddef.h>
#include "bloom_filter.h"

uint64_t calc_hash(const char* str, uint64_t modulus, uint64_t seed) {
    const uint64_t base = 131 + seed;
    uint64_t hash = 0;
    const unsigned char* s = (const unsigned char*)str;
    while (*s) {
        hash = (hash * base + *s++) % modulus;
    }
    return hash;
}

void bloom_init(struct BloomFilter* bloom_filter, uint64_t set_size, hash_fn_t hash_fn, uint64_t hash_fn_count) {
    bloom_filter->set_size = set_size;
    bloom_filter->hash_fn = hash_fn;
    bloom_filter->hash_fn_count = hash_fn_count;
    uint64_t words = (set_size + (64 - 1)) / 64;
    bloom_filter->set = (uint64_t*)malloc(words * sizeof(uint64_t));
}

void bloom_destroy(struct BloomFilter* bloom_filter) {
    if (bloom_filter == NULL) {
        return;
    }

    if (bloom_filter->set != NULL) {
        free(bloom_filter->set);
        bloom_filter->set = NULL;
    }

    bloom_filter->set_size = 0;
    bloom_filter->hash_fn_count = 0;
    bloom_filter->hash_fn = NULL;
}

bool check_bit(struct BloomFilter* bloom_filter, uint64_t bit_idx) {
    uint64_t word = bit_idx / 64;
    uint64_t pos = bit_idx % 64;
    uint64_t mask = 1ULL << pos;
    return (bloom_filter->set[word] & mask) != 0;
}

void set_bit(struct BloomFilter* bloom_filter, uint64_t bit_idx) {
    uint64_t word = bit_idx / 64;
    uint64_t pos = bit_idx % 64;
    uint64_t mask = 1ULL << pos;
    bloom_filter->set[word] |= mask;
}

void bloom_insert(struct BloomFilter* bloom_filter, Key key) {
    for (uint64_t i = 0; i < bloom_filter->hash_fn_count; ++i) {
        uint64_t pos = bloom_filter->hash_fn(key, bloom_filter->set_size, i);
        if (pos >= bloom_filter->set_size && bloom_filter->set_size > 0) {
            pos %= bloom_filter->set_size;
        }
        set_bit(bloom_filter, pos);
    }
}

bool bloom_check(struct BloomFilter* bloom_filter, Key key) {
    for (uint64_t i = 0; i < bloom_filter->hash_fn_count; ++i) {
        uint64_t pos = bloom_filter->hash_fn(key, bloom_filter->set_size, i);
        if (pos >= bloom_filter->set_size && bloom_filter->set_size > 0) {
            pos %= bloom_filter->set_size;
        }
        if (!check_bit(bloom_filter, pos)) {
            return false;
        }
    }
    return true;
}
