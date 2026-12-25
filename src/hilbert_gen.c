#include "hilbert_gen.h"
#include "assert.h"
#include <string.h>

void hilbert_curve_generate(uint8_t* curve, uint8_t order) {
    if (order == 0 || order > 15) {
        return;
    }
    assert(curve);
    // store 1st order curve as the first byte
    curve[0] = HILBERT_CURVE_RIGHT | (HILBERT_CURVE_UP << 2) | (HILBERT_CURVE_LEFT << 4) |
               (HILBERT_CURVE_UP << 6);
    if (order == 1) {
        return;
    }
    // store 2nd order curve as the first word
    // these operations are explained in comments below
    curve[1] = curve[0] ^ 0x55;
    curve[2] = curve[1] ^ 0xC0;
    curve[3] = ~curve[2];

    // main procedure for order 2 and above
    for (uint8_t i = 2; i < order; ++i) {
        // block size in bytes (4 bytes per 32-bit word)
        uint32_t block_bytes = 1u << (2 * i - 2);
        // obtain the second and third quadrant by copying the transpose of the first quadrant
        for (uint32_t j = 0; j < block_bytes; j += sizeof(uint32_t)) {
            // XOR with 0x55555555 eg 0b01010101... flips every other bit
            // this maps to a transpose operation in directional bit encoding
            uint32_t word;
            memcpy(&word, curve + j, sizeof(word));
            word ^= 0x55555555u;
            memcpy(curve + j + block_bytes, &word, sizeof(word));
            memcpy(curve + j + 2 * block_bytes, &word, sizeof(word));
        }
        // anti-transpose the tail of the third quadrant to connect to the fourth quadrant
        curve[3 * block_bytes - 1] ^= 0xC0;
        // obtain the fourth quadrant by copy the anti-transpose of the third quadrant
        uint8_t* third = curve + 2 * block_bytes;
        for (uint32_t j = 0; j < block_bytes; j += sizeof(uint32_t)) {
            // inverting bits map to the anti-transpose operation in directional bit encoding
            uint32_t word;
            memcpy(&word, third + j, sizeof(word));
            word = ~word;
            memcpy(third + j + block_bytes, &word, sizeof(word));
        }
    }
}
