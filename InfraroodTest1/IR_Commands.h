#ifndef _IR_COMMANDS_H_
#define _IR_COMMANDS_H_
// All sections are placed from to to bottom on the remote

#define IR_Command_Power    0xFD
#define IR_Command_Source   0xFE

// NUMBERS
#define IR_Command_1 0xFB
#define IR_Command_2 0xFA
#define IR_Command_3 0xF9
#define IR_Command_4 0xF7
#define IR_Command_5 0xF6
#define IR_Command_6 0xF5
#define IR_Command_7 0xF3
#define IR_Command_8 0xF2
#define IR_Command_9 0xF1
#define IR_Command_0 0xEE

#define IR_Command_TTX_MIX  0xD3
#define IR_Command_PRE_CH   0xEC

#define IR_Command_Mute         0xF0
#define IR_Command_Volume_Up    0xF8
#define IR_Command_Volume_Down  0xF4
#define IR_Command_Channel_Up   0xED
#define IR_Command_Channel_Down 0xEF
#define IR_Command_Channel_List 0x94

#define IR_Command_MEDIA_P  0x73
#define IR_Command_Menu     0xE5
#define IR_Command_GUIDE    0xB0

#define IR_Command_TOOLS    0xB4
#define IR_Command_INFO     0xE0

// ARROWS
#define IR_Command_ARROW_UP        0x9f
#define IR_Command_ARROW_DONW      0x9E
#define IR_Command_ARROW_RIGHT     0x9D
#define IR_Command_ARROW_LEFT      0x9A
#define IR_Command_ARROW_MIDDLE    0x97

#define IR_Command_RETURN   0x75
#define IR_Command_EXIT     0xD2

#define IR_Command_COLORED_A    0x93
#define IR_Command_COLORED_B    0xEB
#define IR_Command_COLORED_C    0xEA
#define IR_Command_COLORED_D    0xE9

#define IR_Command_P_MODE   0x72
#define IR_Command_S_MODE   0xD4
#define IR_Command_DUAL     0xFF
#define IR_Command_AD       0xD8
#define IR_Command_P_SIZE   0xC1
#define IR_Command_SUBT     0xDA

#define IR_Command_FASTBACKWARD 0xA4
#define IR_Command_PAUSE        0xB5
#define IR_Command_FASTFORWARD  0xB7

#define IR_Command_RECORD       0xB6
#define IR_Command_PLAY         0xB8
#define IR_Command_SQUARE       0xB9

#endif