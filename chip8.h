#ifndef CHIP8_H
#define CHIP8_H

#include <stdint.h>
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
    uint8_t drawFlag;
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

void initialize(Chip8 *cpu);
int loadrom(Chip8 *cpu, const char *filename);
uint16_t fetch(Chip8 *cpu);
Instruction decode(uint16_t opcode);
void execute(Chip8 *cpu, Instruction instrSet);

#endif