#include <iostream>
#include "chip8.h"
#include "display.h"

int main()
{
    initialize();

    if (!loadRom("Airplane.ch8"))
    {
        return 1;
    }
    if (!setup_graphics())
    {
        return 1;
    }

    bool running = true;
    int cycles_per_frame = 10;
    bool is_beeping = false;

    while (running)
    {
        for (int i = 0; i < cycles_per_frame; i++)
        {
            handle_input(keypad, &running);
            if (!running)
            {
                break;
            }
            runCPUCycle();
        }

        if (delay_timer > 0)
        {
            delay_timer--;
        }
        if (sound_timer > 0)
        {
            if (!is_beeping) {
                SDL_PauseAudio(0);//play
                is_beeping = true;
            }
            sound_timer--;
        }
        else // sound_timer is 0
        {
            if (is_beeping) {
                SDL_PauseAudio(1);//pause
                is_beeping = false;
            }
        }

        draw_graphics(display);

        // Wait to cap at 60fps
        // 1000ms / 60 = ~16.6ms per frame
        SDL_Delay(16);
    }

    // 6. Clean up and exit
    if(is_beeping){
        SDL_PauseAudio(1);
    }
    cleanup();
    return 0;
}