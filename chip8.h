#pragma once
#define CHIP8_H

//Global Vars
extern unsigned char mem[4096];
extern unsigned char reg[16];
extern unsigned short index_reg;
extern unsigned short pc;
extern unsigned char sp;
extern unsigned short stack[16];
extern unsigned char delay_timer;
extern unsigned char sound_timer;
extern bool display[64][32];
extern bool keypad[16];

//Func prototypes
void initialize();
bool loadRom(const char* filename);
void runCPUCycle();

void clearDisplay();