#include "chip8.h"
#include <ctime>
#include <cstdlib>
#include <fstream>
#include <iostream>

unsigned char mem[4096];
// Programs must begin from location 512 0x200
// 0xF00 to 0xFFF are for display refresh
// 0xEA0 to 0xEFF are for call stack and other vars

// 16 1byte Registers V0 to VF
unsigned char reg[16];
unsigned short index_reg;
unsigned short pc;
unsigned char sp;
unsigned short stack[16];

unsigned char delay_timer;
unsigned char sound_timer;

bool display[64][32];
bool keypad[16];

const unsigned char chip8_fontset[80] =
    {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

void initialize()
{
    srand(time(NULL));

    pc = 0x200;
    sp = 0;
    index_reg = 0;
    delay_timer = 0;
    sound_timer = 0;

    for (int i = 0; i < 4096; i++)
    {
        mem[i] = 0;
    }

    // Put fontset in appropriate location
    for (int i = 0; i < 80; i++)
    {
        mem[i] = chip8_fontset[i];
    }

    for (int i = 0; i < 16; i++)
    {
        reg[i] = 0;
        stack[i] = 0;
        keypad[i] = 0;
    }
    // clearDisplay();
}

bool loadRom(const char *filename)
{
    std::ifstream file(filename, std::ios::binary | std::ios::ate);

    if (!file.is_open())
    {
        std::cerr << "Error: Could not open ROM file: " << filename << std::endl;
        return false;
    }

    std::streampos size = file.tellg();

    if (size > (4096 - 0x200))
    {
        std::cerr << "Error: ROM file is too large! Size: " << size << std::endl;
        file.close();
        return false;
    }

    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char *>(&mem[0x200]), size);

    if (!file.good())
    {
        std::cerr << "Error: Failed to read ROM file." << std::endl;
        file.close();
        return false;
    }

    file.close();
    std::cout << "Successfully loaded ROM: " << filename << std::endl;
    return true;
}

void runCPUCycle()
{
    // Fetch
    // Instrucitons are 2 bytes so the need to be mereged and PC increases by 2
    unsigned char i1 = mem[pc];
    unsigned char i2 = mem[pc + 1];
    unsigned short instruction = (i1 << 8) | i2;
    pc += 2;

    // Decode
    unsigned short opcode = instruction & 0xF000;
    switch (opcode)
    {
    case 0x0000:
    {
        if ((instruction & 0x0FFF) == 0x00E0)
        {
            clearDisplay();
        }
        else if ((instruction & 0x0FFF) == 0x00EE)
        {
            if (sp == 0)
            {
                std::cerr << "FATAL: Stack underflow!" << std::endl;
                exit(1);
            }
            sp--;
            pc = stack[sp];
        }
        break;
    }
    case 0x1000:
    {
        unsigned short jmpaddr = instruction & 0x0FFF;
        pc = jmpaddr;
        break;
    }
    case 0x2000:
    {
        if (sp >= 16)
        {
            std::cerr << "FATAL: Stack overflow!" << std::endl;
            exit(1);
        }
        unsigned short jmpaddr = instruction & 0x0FFF;
        stack[sp] = pc;
        sp++;
        pc = jmpaddr;
        break;
    }

    case 0x3000:
    {
        unsigned char currentReg = (instruction & 0x0F00) >> 8;
        unsigned char value = instruction & 0x0FF;
        if (reg[currentReg] == value)
        {
            pc += 2;
        }
        break;
    }

    case 0x4000:
    {
        unsigned char regR = (instruction & 0x0F00) >> 8;
        unsigned char value = instruction & 0x0FF;
        if (reg[regR] != value)
        {
            pc += 2;
        }
        break;
    }

    case 0x5000:
    {
        unsigned char regR = (instruction & 0x0F00) >> 8;
        unsigned char regY = (instruction & 0x0F0) >> 4;
        if (reg[regR] == reg[regY])
        {
            pc += 2;
        }
        break;
    }

    case 0x6000:
    {
        unsigned char regR = (instruction & 0x0F00) >> 8;
        unsigned char constant = instruction & 0x00FF;
        reg[regR] = constant;
        break;
    }
    case 0x7000:
    {
        unsigned char regR = (instruction & 0x0F00) >> 8;
        unsigned char constant = instruction & 0x00FF;
        reg[regR] = reg[regR] + constant;
        break;
    }

    case 0x8000:
    {
        unsigned char X = (instruction & 0x0F00) >> 8;
        unsigned char Y = (instruction & 0x00F0) >> 4;
        if ((instruction & 0x000F) == 0x0000)
        {
            reg[X] = reg[Y];
        }
        else if ((instruction & 0x000F) == 0x0001)
        {
            reg[X] = reg[Y] | reg[X];
        }
        else if ((instruction & 0x000F) == 0x0002)
        {
            reg[X] = reg[Y] & reg[X];
        }
        else if ((instruction & 0x000F) == 0x0003)
        {
            reg[X] = reg[Y] ^ reg[X];
        }
        else if ((instruction & 0x000F) == 0x0004)
        {
            unsigned short sum = reg[X] + reg[Y];
            reg[15] = (sum > 255) ? 1 : 0;
            reg[X] = sum & 0xFF;
        }
        else if ((instruction & 0x000F) == 0x0005)
        {
            reg[15] = (reg[X] >= reg[Y]) ? 1 : 0;
            reg[X] = reg[X] - reg[Y];
        }
        else if ((instruction & 0x000F) == 0x0006)
        {
            reg[15] = reg[X] & 0x1;
            reg[X] = reg[X] >> 1;
        }
        else if ((instruction & 0x000F) == 0x0007)
        {
            reg[15] = (reg[Y] >= reg[X]) ? 1 : 0;
            reg[X] = reg[Y] - reg[X];
        }
        else if ((instruction & 0x000F) == 0x000E)
        {
            reg[15] = (reg[X] & 0x80) >> 7;
            reg[X] = reg[X] << 1;
        }
        break;
    }

    case 0x9000:
    {
        unsigned char X = (instruction & 0x0F00) >> 8;
        unsigned char Y = (instruction & 0x00F0) >> 4;
        if (reg[X] != reg[Y])
        {
            pc += 2;
        }
        break;
    }

    case 0xA000:
    {
        unsigned short constant = (instruction & 0x0FFF);
        index_reg = constant;
        break;
    }

    case 0xB000:
    {
        unsigned short constant = (instruction & 0x0FFF);
        pc = constant + reg[0];
        break;
    }

    case 0xC000:
    {
        unsigned char X = (instruction & 0x0F00) >> 8;
        unsigned char NN = instruction & 0x00FF;
        reg[X] = (rand() % 256) & NN;
        break;
    }

    case 0xD000:
    {
        unsigned char X = reg[(instruction & 0x0F00) >> 8] % 64;
        unsigned char Y = reg[(instruction & 0x00F0) >> 4] % 32;
        unsigned char height = instruction & 0x000F;
        reg[15] = 0;
        for (int row = 0; row < height; row++)
        {
            unsigned char sprite_byte = mem[index_reg + row];
            for (int col = 0; col < 8; col++)
            {
                if ((sprite_byte & (0x80 >> col)) != 0)
                {
                    int screenX = (X + col) % 64;
                    int screenY = (Y + row) % 32;
                    if (display[screenX][screenY] == true)
                    {
                        reg[15] = 1;
                    }
                    display[screenX][screenY] = !display[screenX][screenY];
                }
            }
        }
        break;
    }

    case 0xE000:
    {
        unsigned char X = (instruction & 0x0F00) >> 8;
        unsigned char key_index = reg[X];
        if ((instruction & 0x00FF) == 0x009E)
        {
            if (keypad[key_index] == true)
            {
                pc += 2;
            }
        }
        else if ((instruction & 0x00FF) == 0x00A1)
        {
            if (keypad[key_index] == false)
            {
                pc += 2;
            }
        }
        break;
    }
    case 0xF000:
    {

        unsigned char X = (instruction & 0x0F00) >> 8;
        switch (instruction & 0x00FF)
        {
        case 0x0007:
        {
            reg[X] = delay_timer;
            break;
        }
        case 0x000A:
        {
            bool key_pressed = false;
            for (int i = 0; i < 16; i++)
            {
                if (keypad[i] == true)
                {
                    reg[X] = i;
                    key_pressed = true;
                    break;
                }
            }
            if (key_pressed == false)
            {
                pc -= 2;
            }
            break;
        }

        case 0x0015:
        {
            delay_timer = reg[X];
            break;
        }

        case 0x0018:
        {
            sound_timer = reg[X];
            break;
        }

        case 0x001E:
        {
            index_reg = index_reg + reg[X];
            break;
        }

        case 0x0029:
        {
            index_reg = reg[X] * 5;
            break;
        }

        case 0x0033:
        {
            unsigned char value = reg[X];
            mem[index_reg + 0] = (value / 100) % 10;
            mem[index_reg + 1] = (value / 10) % 10;
            mem[index_reg + 2] = value % 10;
            break;
        }

        case 0x0055:
        {
            for (int i = 0; i <= X; i++)
            {
                mem[index_reg + i] = reg[i];
            }
            index_reg = index_reg + X + 1;
            break;
        }

        case 0x0065:
        {
            for (int i = 0; i <= X; i++)
            {
                reg[i] = mem[index_reg + i];
            }
            index_reg = index_reg + X + 1;
            break;
        }
        }
        break;
    }
    default:
    {
        break;
    }
    }
}

void clearDisplay()
{
    for (int i = 0; i < 64; i++)
    {
        for (int j = 0; i < 32; j++)
            display[i][j] = 0;
        }
    }