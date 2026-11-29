#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>
#include <time.h>
#include <math.h>

#include "chip8.h"


static const SDL_Scancode keymap[16] = {
    SDL_SCANCODE_0, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3,
    SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R,
    SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_F,
    SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_V 
};
uint8_t running = 1;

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