#ifndef QR_ROM_H
#define QR_ROM_H

#include <stdint.h>

#define QR_VERSION          3
#define QR_SIZE             29
#define QR_ALIGN_CORNER     20

#define MAX_BLOCK_LEN       70

typedef struct {
   uint8_t data_blocks;
   uint8_t data_codewords;
   uint8_t data_codewords_per_block;
   uint8_t ec_per_block;
} QR_Data;

/* Index: 0 = L, 1 = M, 2 = Q, 3 = H */
const QR_Data QR_V3_DATA[4] = {
    { 1, 55, 55, 15 },
    { 1, 44, 44, 26 },
    { 2, 34, 17, 18 },
    { 2, 26, 13, 22 }
};

#define MAX_EC_PER_BLOCK 29

const uint8_t polynomial_generator_v3[4][MAX_EC_PER_BLOCK] = {
    {29,196,111,163,112,74,10,105,105,139,132,151,32,134,26,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {246,51,183,4,136,98,199,152,77,56,206,24,145,40,209,117,233,42,135,68,70,144,146,77,43,94,0,0,0},
    {239,251,183,113,149,175,199,215,240,220,73,82,173,75,32,67,217,146,0,0,0,0,0,0,0,0,0,0,0},
    {89,179,131,176,182,244,19,189,69,40,28,137,29,123,67,253,86,218,230,26,145,245,0,0,0,0,0,0,0}
};

const uint16_t Version_Bits[4] = {
    0x77C4,  // L: 111011111000100
    0x5412,  // M: 101010000010010
    0x355F,  // Q: 011010101011111
    0x1689   // H: 001011010001001
};

#endif
