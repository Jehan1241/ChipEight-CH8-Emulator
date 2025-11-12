#pragma once
#define DISPLAY_H
#include <SDL2/SDL.h>

bool setup_graphics();
void cleanup();
void draw_graphics(bool display[64][32]); // Takes the display as an argument
void handle_input(bool keypad[16], bool* running); // Takes the keypad as an argument
void audio_callback(void* userdata, Uint8* stream, int len);