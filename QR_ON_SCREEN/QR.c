#include <string.h>
#include <stdint.h>
#include <stdio.h>

#include "QR.h"
#include "QR_ROM.h"
 
/* Bron HEEL BELANGERIJK
    https://raw.githubusercontent.com/yansikeim/QR-Code/master/ISO%20IEC%2018004%202015%20Standard.pdf 
*/

#define MASK(x, y, data) ((x + y) % 2) == 0 ? ~data : data

bool Is_Data(int x, int y){
    if (x < 9 && y < 9){
        return false;
    }
    else if(x < 9 && y >= QR_SIZE - 8){
        return false;
    }
    else if(x >= QR_SIZE - 8 && y < 9){
        return false;
    }
    else if(x >= QR_ALIGN_CORNER && x <= QR_ALIGN_CORNER + 4){
        if(y >= QR_ALIGN_CORNER && y <= QR_ALIGN_CORNER + 4){
            return false;
        }
    }
    if (x == 6 || y == 6){
        return false;
    }
    return true;
}

uint8_t add_GF_256(uint8_t num1, uint8_t num2){
    return num1 ^ num2;
}

uint8_t multiply_GF_256(uint8_t num1, uint8_t num2){
    uint16_t num1_large = num1;
    uint8_t result = 0;
    while (num2){
        if (num2 & 1){ // is next bit 1
            result = add_GF_256(result, (uint8_t)num1_large);
        }
        num1_large = num1_large << 1;

        if (num1_large & 0x100){
            num1_large = num1_large ^ 0x11D;
        }

        num2 = num2 >> 1;
    }

    return result;
}

uint8_t pick_ecc_level(size_t len) {
    for (uint8_t level = 3; level < 10; level--){
        if (len <= QR_V3_DATA[level].data_codewords){
            return level;
        }
    }
    return 100;
}
 
bool generate_QR_Code(unsigned char *text, QR_Pixel_Callback Callback, void *data) {
    (void)Callback; (void)data;

    uint8_t len = (uint8_t)strlen((char *)text);
    uint8_t level = pick_ecc_level(len);
    printf("Level :%d\n", level);
    uint8_t Data_Encoding_Buffer[MAX_BLOCK_LEN];
    uint8_t text_offset = 0;
    uint8_t *ec_start = Data_Encoding_Buffer + QR_V3_DATA[level].data_codewords;

    memset(&Data_Encoding_Buffer, 0, MAX_BLOCK_LEN);

    if (level > 10) {
        return false;
    }
 
    // Making the 3 squares in the corners
    uint8_t color;
    for (uint8_t x = 0; x < 8; x++){
        for(uint8_t y = 0; y < 8; y++){
            color = 1;
            if((x == 7) || (y == 7)){
                color = 0;
            }
            else if((x == 5) && (y != 0 && y != 6)){
                color = 0;
            }
            else if((x ==1) && (y != 0 && y != 6)){
                color = 0;
            }
            else if((y == 5) && (x != 0 && x != 6)){
                color = 0;
            }
            else if((y ==1) && (x != 0 && x != 6)){
                color = 0;
            }
            Callback(data, x, y, color);
            Callback(data, QR_SIZE - x - 1, y, color);
            Callback(data, x, QR_SIZE - y - 1, color);
        } 
    }

    // Allignement Square in the middle
    for (uint8_t x = 0; x < 5; x++){
        for (uint8_t y = 0; y < 5; y++){
            color = 0;
            if ((x == 4) || (x == 0) || (y == 4) || (y == 0)){
                color = 1;
            }
            if ((x == 2) && (y == 2)){
                color = 1;
            }
            Callback(data, x + QR_ALIGN_CORNER, y + QR_ALIGN_CORNER, color);
        }
    }

    // Timing strips
    color = 1;
    for (uint8_t i = 0; i < QR_SIZE - 14; i++){
        Callback(data, 6, 6 + i, color);
        Callback(data, 6 + i, 6, color);
        color = !color;
    }

    // THE BLACK PIXEL
    Callback(data, 8, QR_ALIGN_CORNER + 1, true);

    uint8_t i;
    uint8_t pad_id = 0;
    uint8_t blocks = QR_V3_DATA[level].data_blocks;
    uint8_t ec_blocks = QR_V3_DATA[level].ec_per_block;
    for (int block = 0; block < blocks; block++){
        /* Data encoding
            Dit staat in 7.4.5 Op pagina 36

            Aantal bits is B
            B = M + C + 8D

            M = 4 Byte mode = 0100
            C = 8 Count of characters 
            D = Number of input characters
        */
        if (block == 0){
            Data_Encoding_Buffer[0] = 0x40;
            Data_Encoding_Buffer[0] |= len >> 4;
            Data_Encoding_Buffer[blocks] |= len << 4;
            i = blocks;
        }
        else {
            i = 1;
        }

        for (; i < QR_V3_DATA[level].data_codewords + block; i += blocks){
            if (text_offset < len){
                Data_Encoding_Buffer[0 + i] |= text[text_offset] >> 4;
                if (blocks + i >= QR_V3_DATA[level].data_codewords && blocks != 1){
                    Data_Encoding_Buffer[1] |= text[text_offset] << 4;
                }
                else{
                    Data_Encoding_Buffer[blocks + i] |= text[text_offset] << 4;
                }
                text_offset++;
            }
            else if (text_offset == len){
                text_offset++;
            }
            else {
                if (pad_id){
                    Data_Encoding_Buffer[i] = 0x11;
                    pad_id = 0;
                }
                else {
                    Data_Encoding_Buffer[i] = 0xEC;
                    pad_id = 1;
                }
            }
        }
    
        /* Calculating error correction*/
        int start = 0;
        if (block == 1){
            start++;
            ec_start++;
        }
        for (; start < QR_V3_DATA[level].data_codewords; start += blocks){
            uint8_t digit = Data_Encoding_Buffer[start] ^ ec_start[0];
            for (int y = 0; y < ec_blocks; y++){
                ec_start[y * blocks] = ec_start[(y + 1) * blocks] ^ multiply_GF_256(digit, polynomial_generator_v3[level][y]);
            }
            ec_start[(ec_blocks - 1) * blocks] = multiply_GF_256(digit, polynomial_generator_v3[level][ec_blocks - 1]);
        }
    }   

    /* Placing data inside the 
    qr code With mask*/
    int bit_id = 0;
    int byte_id = 0;
    int y;
    int loop_inc = -1;
    int loop_start = QR_SIZE - 1;

    for (int x = QR_SIZE - 1; x >=0; x -= 2){
        if (x == 6) {
            x = 5;
        }

        for(y = loop_start; y < QR_SIZE && y >= 0; y += loop_inc){
            if (Is_Data(x, y)){
                if (byte_id < MAX_BLOCK_LEN){
                    Callback(data, x, y, MASK(x, y, Data_Encoding_Buffer[byte_id] >> (7 - bit_id) & 0x01));
                    bit_id++;
                    if (bit_id > 7){
                        bit_id = 0;
                        byte_id++;
                    }
                }
                else {
                    Callback(data, x, y, MASK(x, y, 0));
                }
            }
            if (Is_Data(x - 1, y)){
                if (byte_id < MAX_BLOCK_LEN){
                    Callback(data, x - 1, y, MASK(x - 1, y, Data_Encoding_Buffer[byte_id] >> (7 - bit_id) & 0x01));
                    bit_id++;
                    if (bit_id > 7){
                        bit_id = 0;
                        byte_id++;
                    }
                }
                else {
                    Callback(data, x - 1, y, MASK(x - 1, y, 0));
                }
            }
        }
        if (loop_inc == 1){
            loop_start = QR_SIZE - 1;
            loop_inc = -1;
        }
        else{
            loop_start = 0;
            loop_inc = 1;
        }
    }


    /*Print version bits 
    repeatition 1*/
    bit_id = 0;
    for (int x = 0; x < 9; x++){
        if (x == 6){
            x = 7;
        }
        Callback(data, x, 8, Version_Bits[level] >> (14 - bit_id) & 0x01);
        bit_id++;
    }
    for (int y = 0; y < 8; y++){
        if (y == 6){
            y = 7;
        }
        Callback(data, 8, y, Version_Bits[level] >> (14 - bit_id) & 0x01);
        bit_id++;
    }

    /*Print version bits 
    repeatition 2*/
    bit_id = 0;
    for (int y = QR_SIZE - 1; y > QR_SIZE - 8; y--){
        Callback(data, 8, y, Version_Bits[level] >> (14 - bit_id) & 0x01);
        bit_id++;
    }
    for (int x = QR_SIZE - 8; x < QR_SIZE; x++){
        Callback(data, x, 8, Version_Bits[level] >> (14 - bit_id) & 0x01);
        bit_id++;
    }

    for (size_t i = 0; i < 70; i++) {
        uint8_t b = Data_Encoding_Buffer[i];

        printf(" %02X", b);

    }
    printf("\n");

    return true;
}
 