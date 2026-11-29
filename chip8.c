#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>
#include <time.h>
#include <math.h>

typedef struct
{
    uint8_t memory[4096];

    uint8_t V[16];
    uint16_t PC;
    uint16_t I;

    uint16_t stack[16];
    uint8_t SP;

    uint8_t delayTimer;
    uint8_t soundTimer;

    uint8_t display[64 * 32];
    uint8_t keypad[16];
} Chip8;

typedef struct
{
    uint16_t opcode;
    uint8_t instr;
    uint8_t reg;
    uint8_t reg2;
    uint8_t value;
    uint16_t addr;
    uint8_t n;
} Instruction;
const uint8_t font[80] = {
    // 0
    0xF0, 0x90, 0x90, 0x90, 0xF0,
    // 1
    0x20, 0x60, 0x20, 0x20, 0x70,
    // 2
    0xF0, 0x10, 0xF0, 0x80, 0xF0,
    // 3
    0xF0, 0x10, 0xF0, 0x10, 0xF0,
    // 4
    0x90, 0x90, 0xF0, 0x10, 0x10,
    // 5
    0xF0, 0x80, 0xF0, 0x10, 0xF0,
    // 6
    0xF0, 0x80, 0xF0, 0x90, 0xF0,
    // 7
    0xF0, 0x10, 0x20, 0x40, 0x40,
    // 8
    0xF0, 0x90, 0xF0, 0x90, 0xF0,
    // 9
    0xF0, 0x90, 0xF0, 0x10, 0xF0,
    // A
    0xF0, 0x90, 0xF0, 0x90, 0x90,
    // B
    0xE0, 0x90, 0xE0, 0x90, 0xE0,
    // C
    0xF0, 0x80, 0x80, 0x80, 0xF0,
    // D
    0xE0, 0x90, 0x90, 0x90, 0xE0,
    // E
    0xF0, 0x80, 0xF0, 0x80, 0xF0,
    // F
    0xF0, 0x80, 0xF0, 0x80, 0x80
};

static const SDL_Scancode keymap[16] = {
    SDL_SCANCODE_0, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3,
    SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R,
    SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_F,
    SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_V 
};
uint8_t running = 1;

void initialize(Chip8 *cpu){
    memset(cpu, 0, sizeof(Chip8));
    memcpy(cpu->memory + 0x050, font, sizeof(font));
    cpu->PC = 0x200;
}

int loadrom(Chip8 *cpu, const char *filename){
    uint8_t buf[3585];
    FILE *file = fopen(filename, "rb");
    if (file == NULL){
        printf("Could not open file\n");
        return 1;
    }
    size_t bytes = fread(buf, 1, sizeof(buf), file);
    if (ferror(file)){
        printf("There was an error reading the file");
        fclose(file);
        return 1;
    }
    if (bytes > 3584){
        printf("File too large\n");
        fclose(file);
        return 1;
    }
    memcpy(&(cpu->memory[0x200]), buf, bytes);
    fclose(file);
    printf("Finished\n");
    return 0;
}

double getTimeSeconds(void) {
    LARGE_INTEGER frequency;
    LARGE_INTEGER counter;

    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&counter);

    return (double)counter.QuadPart / frequency.QuadPart;
}

void updateTimers(Chip8 *cpu) {
    if (cpu->delayTimer > 0) {
        cpu->delayTimer--;
    }

    if (cpu->soundTimer > 0) {
        cpu->soundTimer--;
    }
}

void draw(Chip8 *cpu, uint8_t x, uint8_t y, uint8_t n) {
    cpu->V[0xF] = 0;
    for (int row = 0; row < n; row++) {
        uint8_t spriteByte = cpu->memory[cpu->I + row];
        for (int col = 0; col < 8; col++) {
            uint8_t pixel = (spriteByte >> (7 - col)) & 1;
            int drawX = (x + col) % 64;
            int drawY = (y + row) % 32;
            int index = drawX + (drawY * 64);

            if (pixel && cpu->display[index]) {
                cpu->V[0xF] = 1;
            }
            cpu->display[index] ^= pixel;
        }
    }
}

uint16_t fetch(Chip8 *cpu){
    uint8_t bytes[2];
    for (int i=0; i<2; i++){
        bytes[i] = cpu->memory[cpu->PC];
        cpu->PC += 0x1;
    }
    uint16_t opcode = bytes[0] << 8 | bytes[1];
    return opcode;
}

void execute(Chip8 *cpu, Instruction instrSet){
    uint8_t vx, vy;
    uint16_t sum;
    uint8_t uints[3];
    switch (instrSet.instr)
    {
    case 0x0:
        if (instrSet.opcode == 0x00EE){
            if (cpu->SP > 0) {
                cpu->SP--;
                cpu->PC = cpu->stack[cpu->SP];
            }
        }
        if (instrSet.opcode == 0x00E0){
            memset(cpu->display, 0, sizeof(cpu->display));
        }
        break;
    case 0x1:
        cpu->PC = instrSet.addr;
        break;
    case 0x2:
        if (cpu->SP < 16) {
            cpu->stack[cpu->SP] = cpu->PC;
            cpu->SP++;
            cpu->PC = instrSet.addr;
        }
        break;
    case 0x3:
        if (cpu->V[instrSet.reg] == instrSet.value) cpu->PC += 0x2;
        break;
    case 0x4:
        if (cpu->V[instrSet.reg] != instrSet.value) cpu->PC += 0x2;
        break;
    case 0x5:
        if (instrSet.n == 0 && cpu->V[instrSet.reg] == cpu->V[instrSet.reg2]) cpu->PC += 0x2;
        break;
    case 0x6:
        cpu->V[instrSet.reg] = instrSet.value;
        break;
    
    case 0x7:
        cpu->V[instrSet.reg] += instrSet.value;
        break;
    case 0x8:
        vx = cpu->V[instrSet.reg];
        vy = cpu->V[instrSet.reg2];
        if (instrSet.n == 0) cpu->V[instrSet.reg] = vy;
        if (instrSet.n == 1) cpu->V[instrSet.reg] = vx | vy;
        if (instrSet.n == 2) cpu->V[instrSet.reg] = vx & vy;
        if (instrSet.n == 3) cpu->V[instrSet.reg] = vx ^ vy;
        if (instrSet.n == 4){
            sum = vx + vy;
            cpu->V[instrSet.reg] = sum & 0xFF;
            cpu->V[0xF] = (sum > 255);
        }
        if (instrSet.n == 5){
            cpu->V[0xF] = (vx >= vy);
            cpu->V[instrSet.reg] = vx - vy;
        }
        if (instrSet.n == 6){
            cpu->V[0xF] = vx & 0x01;
            cpu->V[instrSet.reg] = vx >> 1;
        }
        if (instrSet.n == 7){
            cpu->V[0xF] = (vy >= vx);
            cpu->V[instrSet.reg] = vy - vx;
        }
        if (instrSet.n == 0xE){
            cpu->V[0xF] = vx >> 7 & 0x01;
            cpu->V[instrSet.reg] = vx << 1;
        }
        break;
    case 0x9:
        if (instrSet.n == 0 && cpu->V[instrSet.reg] != cpu->V[instrSet.reg2]) cpu->PC += 0x2;
        break;
    case 0xA:
        cpu->I = instrSet.addr;
        break;
    case 0xB:
        cpu->PC = instrSet.addr + cpu->V[0];
        break;
    case 0xC:
        cpu->V[instrSet.reg] = (rand() % 256) & instrSet.value;
        break;
    case 0xD:

        draw(cpu, cpu->V[instrSet.reg], cpu->V[instrSet.reg2], instrSet.n);
        break;
    case 0xE:
        switch (instrSet.value)
        {
        case 0x9E:
            if (cpu->V[instrSet.reg] < 16 && 
                (cpu->keypad[cpu->V[instrSet.reg]])){
                    cpu->PC += 2;
                }
            break;
        case 0xA1:
            if (cpu->V[instrSet.reg] < 16 && 
                (!cpu->keypad[cpu->V[instrSet.reg]])){
                    cpu->PC += 2;
                }
            break;
        default:
            break;
        }
        break;
    case 0xF:
        switch (instrSet.value)
        {
        case 0x07:
            cpu->V[instrSet.reg] = cpu->delayTimer;
            break;
        case 0x0A:
            for (int i=0; i < 16; i++){
                if (cpu->keypad[i]){
                    cpu->V[instrSet.reg] = i;
                    return;
                }
            }
            cpu->PC -= 2;
            break;
        case 0x15:
            cpu->delayTimer = cpu->V[instrSet.reg];
            break;
        case 0x18:
            cpu->soundTimer = cpu->V[instrSet.reg];
            break;
        case 0x1E:
            cpu->I += cpu->V[instrSet.reg];
            break;
        case 0x29:
            cpu->I = 0x050 + (cpu->V[instrSet.reg] * 5);
            break;
        case 0x33:
            uints[0] = cpu->V[instrSet.reg]/100;
            uints[1] = (cpu->V[instrSet.reg]/10)%10;
            uints[2] = cpu->V[instrSet.reg]%10;
            for(int i=0; i< 3; i++){
                cpu->memory[cpu->I + i] = uints[i];
            }
            break;
        case 0x55:
            for(int i=0; i<=instrSet.reg; i++){
                cpu->memory[cpu->I + i] = cpu->V[i];
            }
            break;
        case 0x65:
            for(int i=0; i<=instrSet.reg; i++){
                cpu->V[i] = cpu->memory[cpu->I + i];
            }
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }
}

Instruction decode(uint16_t opcode){
    Instruction instrSet;
    instrSet.opcode = opcode;
    instrSet.instr = opcode >> 12;
    instrSet.reg = opcode >> 8 & 0x0F;
    instrSet.reg2 = opcode >> 4 & 0xF;
    instrSet.value = opcode & 0xFF;
    instrSet.addr = opcode & 0xFFF;
    instrSet.n = opcode & 0xF;
    return instrSet;
}


void drawPixel(SDL_Renderer *renderer, int x, int y) {
    SDL_Rect rect = {x*10, y*10, 10, 10};
    SDL_RenderFillRect(renderer, &rect);
}

void printDisplay(Chip8 *cpu, SDL_Renderer *renderer) {
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 64; x++) {
            int index = x + (y * 64);

            if (cpu->display[index]) {
                drawPixel(renderer, x, y);
                // printf("#");
            } else {
                // printf(" ");
            }
        }
        // printf("\n");
    }
}

int main(int argc, char *argv[]){
    Chip8 cpu;
    srand((unsigned int)time(NULL));
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow(
        "CHIP-8 Emulator",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        640,
        320,
        SDL_WINDOW_SHOWN
    );

    if (window == NULL) {
        printf("Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL) {
        printf("Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    double currentTime;
    double timeAcc = 0.0;
    double timeInterval = 1.0/60.0;
    double cpuAcc = 0.0;
    double cpuInterval = 1.0 / 600.0;
    double deltaTime;
    initialize(&cpu);
    if (argc != 2){
        return 1;
    }
    if (loadrom(&cpu, argv[1]) != 0) {
        return 1;
    }
    double lastTime;
    // for (int i = 0; i < 16; i++) {
    //     printf("V%X: 0x%02X\n", i, (&cpu)->V[i]);
    // }

    SDL_Event event;
    uint16_t opcode;
    Instruction recv_instr;
    double startTime = getTimeSeconds();
    lastTime = startTime;

    while (running)
    {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            }
        }
        const Uint8 *ks = SDL_GetKeyboardState(NULL);
        for (int i = 0; i < 16; i++) cpu.keypad[i] = ks[keymap[i]];
        currentTime = getTimeSeconds();
        deltaTime = currentTime - lastTime;
        lastTime = currentTime;
        timeAcc += deltaTime;
        while (timeAcc >= timeInterval){
            updateTimers(&cpu);
            timeAcc -= timeInterval;
            // SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            // SDL_RenderClear(renderer);

            // SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            // printDisplay(&cpu, renderer);

            // SDL_RenderPresent(renderer);
        }
        cpuAcc += deltaTime;

        while (cpuAcc >= cpuInterval) {
            opcode = fetch(&cpu);
            // printf("PC: %03X | Opcode: %04X\n", cpu.PC - 2, opcode);
            recv_instr = decode(opcode);
            execute(&cpu, recv_instr);

            cpuAcc -= cpuInterval;
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        printDisplay(&cpu, renderer);

        SDL_RenderPresent(renderer);

    }
    printf("Delay timer: %u\n", (&cpu)->delayTimer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}