#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define MEM_SIZE 65536
#define NUM_REGS 16

// 16 general registers
uint16_t R[NUM_REGS];

// Main memory: 65536 words of 16 bits
uint16_t memory[MEM_SIZE];

// I/O ports
uint16_t ports[256];

// Special registers
uint16_t PC = 0;
uint16_t SP = 0xFFFE;
uint16_t IR = 0;
uint16_t FLAGS = 0;

bool running = true;

// Flag bits
#define FLAG_Z 0x01
#define FLAG_C 0x02
#define FLAG_N 0x04

// Opcodes
enum {
    OP_ADD  = 0x0,
    OP_ADC  = 0x1,
    OP_AND  = 0x2,
    OP_OR   = 0x3,
    OP_NOR  = 0x4,
    OP_CMP  = 0x5,
    OP_PUSH = 0x6,
    OP_POP  = 0x7,
    OP_MW   = 0x8,
    OP_LW   = 0x9,
    OP_SW   = 0xA,
    OP_LDA  = 0xB,
    OP_SBB  = 0xC,
    OP_JNZ  = 0xD,
    OP_INB  = 0xE,
    OP_OUTB = 0xF
};

void update_flags(uint32_t result) {
    FLAGS = 0;

    if ((result & 0xFFFF) == 0)
        FLAGS |= FLAG_Z;

    if (result > 0xFFFF)
        FLAGS |= FLAG_C;

    if (result & 0x8000)
        FLAGS |= FLAG_N;
}

uint16_t fetch(void) {
    return memory[PC++];
}

uint16_t *get_reg(uint8_t index) {
    return &R[index & 0xF];
}

void execute(uint16_t instruction) {
    uint8_t opcode = (instruction >> 12) & 0xF;
    uint8_t dest   = (instruction >> 8)  & 0xF;
    uint8_t src    = (instruction >> 4)  & 0xF;
    uint8_t mode   = instruction & 0x1;
    uint8_t imm8   = instruction & 0xFF;

    uint16_t *rd = get_reg(dest);
    uint16_t *rs = get_reg(src);

    uint16_t operand;

    if (mode == 0)
        operand = *rs;
    else
        operand = imm8;

    uint32_t result;

    switch (opcode) {

        case OP_ADD:
            result = *rd + operand;
            *rd = result & 0xFFFF;
            update_flags(result);
            break;

        case OP_ADC:
            result = *rd + operand + ((FLAGS & FLAG_C) ? 1 : 0);
            *rd = result & 0xFFFF;
            update_flags(result);
            break;

        case OP_AND:
            *rd = *rd & operand;
            update_flags(*rd);
            break;

        case OP_OR:
            *rd = *rd | operand;
            update_flags(*rd);
            break;

        case OP_NOR:
            *rd = ~(*rd | operand);
            update_flags(*rd);
            break;

        case OP_CMP:
            result = *rd - operand;
            update_flags(result);
            break;

        case OP_PUSH:
            memory[--SP] = operand;
            break;

        case OP_POP:
            *rd = memory[SP++];
            break;

        case OP_MW:
            *rd = operand;
            update_flags(*rd);
            break;

        case OP_LW:
            *rd = memory[operand];
            update_flags(*rd);
            break;

        case OP_SW:
            memory[operand] = *rd;
            break;

        case OP_LDA:
            *rd = fetch();
            update_flags(*rd);
            break;

        case OP_SBB:
            result = *rd - operand - ((FLAGS & FLAG_C) ? 1 : 0);
            *rd = result & 0xFFFF;
            update_flags(result);
            break;

        case OP_JNZ:
            if (!(FLAGS & FLAG_Z))
                PC = operand;
            break;

        case OP_INB:
            *rd = ports[operand & 0xFF];
            update_flags(*rd);
            break;

        case OP_OUTB:
            ports[operand & 0xFF] = *rd;

            if ((operand & 0xFF) == 0)
                printf("%u\n", *rd);

            break;
    }
}

void run(void) {
    while (running) {
        IR = fetch();

        if (IR == 0xFFFF) {
            running = false;
            break;
        }

        execute(IR);
    }
}
