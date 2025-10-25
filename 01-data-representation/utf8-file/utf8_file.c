#include "utf8_file.h"
#include <unistd.h>

int bytes_count_uint8(uint8_t byte_1) {
    if ((byte_1 & 0x80) == 0)  {
        return 0;
    }
    if ((byte_1  & 0xE0) == 0xC0) {
        return 1;
    }
    if ((byte_1 & 0xF0) == 0xE0) {
        return 2;
    }
    if ((byte_1 &  0xF8) == 0xF0) {
        return 3;
    }
    if ((byte_1 & 0xFC) == 0xF8) {
        return 4;
    }
    if ((byte_1 & 0xFE) == 0xFC) {
        return 5;
    }
    return -1;
}
size_t bits_needed(uint32_t s) {
    if (s == 0) {
        return 0;
    }
    size_t count = 0;
    while (s != 0) {
        s >>= 1;
        count++;
    }
    return count;
}

int bytes_needed_uint32(uint32_t n) {
   size_t bits = bits_needed(n);
    if (bits <= 7){ 
        return 0; 
    }
    if (bits <= 11){ 
        return 1; 
    }
    if (bits <= 16){ 
        return 2; 
    }
    if (bits <= 21){ 
        return 3; 
    }
    if (bits <= 26){
         return 4; 
    }
    if (bits <= 31){
         return 5; 
    }
    return -1;
}

int utf8_read(utf8_file_t* f, uint32_t* res, size_t count) {
    for(int i = 0; i < count; ++i) {
      res[i] = 0;
      uint8_t rad_byte;
      ssize_t num = read(f->fd, &rad_byte, 1);
      if(num < 0){ 
        return -1; 
     } else if(num == 0){ 
        return i; 
     }
      
      int num_b = bytes_count_uint8(rad_byte);
      if(num_b < 0) { 
        return -1; 
      } else if(num_b == 0) {
        res[i] = rad_byte;
        continue;
      }
      
      int num_bits = 7 - num_b;
      uint8_t mask = (1U << num_bits) - 1; 
      rad_byte = rad_byte & mask;
      res[i] += (uint32_t)rad_byte << (num_b * 6);
      for(size_t j = 1; j <= num_b; ++j){
        uint8_t add = 0;
        ssize_t read_bytes = read(f->fd, &add, 1);
        if(read_bytes == 0){ 
            return i; 
        }
        uint8_t data = add & 0x3F;
        res[i] += (uint32_t)(data) << (6 * (num_b - j));
      }
    }
    return count;
}

int utf8_write(utf8_file_t* f, const uint32_t* str, size_t count) {
    for (int i = 0; i < count; ++i) {
      int num = bytes_needed_uint32(str[i]);
      if(num < 0){ 
        return -1; 
    } else if(num == 0){
        ssize_t count = write(f->fd, str + i, 1);
        if(count == 0) { 
            return i; 
        }
        continue;
    }
      int n = bits_needed(str[i]);
      uint8_t mask = (uint8_t)(0xFFU << (7 - num));
      int shift = n - (6 - num);
      uint8_t data_part = (uint8_t)(str[i] >> shift);
      uint8_t first_byte = mask + data_part;
      ssize_t count = write(f->fd, &first_byte, 1);
      if(count == 0) { 
        return i; 
    }
    for(int j = 0; j < num; ++j) {
        int shift = n - (6 - num) - 6 * (j + 1);    
        uint8_t bits = (uint8_t)(str[i] >> shift) & 0x3F;
        uint8_t add = bits | 0x80; 
        if(write(f->fd, &add, 1) < 0) {
            return -1;
        }
    }     
  }
    return count;
}

utf8_file_t* utf8_fromfd(int fd) {
    utf8_file_t* f = (utf8_file_t*)malloc(sizeof(utf8_file_t));
    f->fd = fd;
    return f;
}