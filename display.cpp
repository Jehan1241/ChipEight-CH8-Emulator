#include "display.h"
#include <iostream>
#include <cmath>



// Sound globals
static const int AMPLITUDE = 28000;
static const int SAMPLE_RATE = 44100;
static double g_wave_position = 0.0;
static const double TONE_HZ = 440.0; // 440 hz = A

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;
const int PIXEL_SCALE = 15; // To enlarge the 64x32 screen

bool setup_graphics()
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }

    window = SDL_CreateWindow("CHIP-8 Emulator",
                              SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              64 * PIXEL_SCALE, 32 * PIXEL_SCALE,
                              SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (window == nullptr)
    {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == nullptr)
    {
        std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    // Maintains aspect ratio
    SDL_RenderSetLogicalSize(renderer, 64, 32);

    SDL_AudioSpec desired_spec, obtained_spec;
    
    desired_spec.freq = SAMPLE_RATE;     
    desired_spec.format = AUDIO_S16SYS;  
    desired_spec.channels = 1;           //mono
    desired_spec.samples = 1024;
    desired_spec.callback = audio_callback;
    desired_spec.userdata = NULL;

    if (SDL_OpenAudio(&desired_spec, &obtained_spec) < 0) {
        std::cerr << "Could not open audio! SDL_Error: " << SDL_GetError() << std::endl;
    }

    return true;
}

void draw_graphics(bool display[64][32])
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    for (int y = 0; y < 32; ++y)
    {
        for (int x = 0; x < 64; ++x)
        {
            if (display[x][y])
            {
                SDL_RenderDrawPoint(renderer, x, y);
            }
        }
    }
    SDL_RenderPresent(renderer);
}

void handle_input(bool keypad[16], bool *running)
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        const Uint8 *state = SDL_GetKeyboardState(NULL);
        keypad[0x1] = state[SDL_SCANCODE_1];
        keypad[0x2] = state[SDL_SCANCODE_2];
        keypad[0x3] = state[SDL_SCANCODE_3];
        keypad[0xC] = state[SDL_SCANCODE_4];

        keypad[0x4] = state[SDL_SCANCODE_Q];
        keypad[0x5] = state[SDL_SCANCODE_W];
        keypad[0x6] = state[SDL_SCANCODE_E];
        keypad[0xD] = state[SDL_SCANCODE_R];

        keypad[0x7] = state[SDL_SCANCODE_A];
        keypad[0x8] = state[SDL_SCANCODE_S];
        keypad[0x9] = state[SDL_SCANCODE_D];
        keypad[0xE] = state[SDL_SCANCODE_F];

        keypad[0xA] = state[SDL_SCANCODE_Z];
        keypad[0x0] = state[SDL_SCANCODE_X];
        keypad[0xB] = state[SDL_SCANCODE_C];
        keypad[0xF] = state[SDL_SCANCODE_V];

        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                *running = false;
            }
        }
    }
}
void cleanup()
{
    SDL_CloseAudio();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void audio_callback(void* userdata, Uint8* stream, int len) {
    Sint16* buffer = (Sint16*)stream;
    int length = len / 2; 
    double step = (TONE_HZ / SAMPLE_RATE);
    for (int i = 0; i < length; i++) {
        buffer[i] = (g_wave_position < 0.5) ? AMPLITUDE : -AMPLITUDE;
        g_wave_position += step;
        if (g_wave_position > 1.0) {
            g_wave_position -= 1.0;
        }
    }
}