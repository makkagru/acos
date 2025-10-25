#include <stdint.h>
#include <string.h>

#include "ieee754_clf.h"

float_class_t classify(double x) {
    uint64_t bits = 0;
    memcpy(&bits, &x, sizeof(x));
    const uint64_t bit_sign = bits >> 63;
    const uint64_t bit_exponent = (bits >> 52) & 0x7FF;
    const uint64_t bit_fraction = bits & 0x000FFFFFFFFFFFFFULL;
    
    if (bit_exponent == 0) {
        if (bit_fraction == 0) {
            return bit_sign ? MinusZero : Zero;
        } else {
            return bit_sign ? MinusDenormal : Denormal;
        }
    }
    
    if (bit_exponent == 0x7FF) {
        if (bit_fraction == 0) {
            return bit_sign ? MinusInf : Inf;
        } else {
            return NaN;
        }
    }       
    return bit_sign ? MinusRegular : Regular;
}
