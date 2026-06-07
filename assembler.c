#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_LINE 256
#define MAX_PROGRAM 1024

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

int get_opcode(char *mnemonic) {
    if (strcmp(mnemonic, "ADD") == 0) return OP_ADD;
    if (strcmp(mnemonic, "ADC") == 0) return OP_ADC;
    if (strcmp(mnemonic, "AND") == 0) return OP_AND;
    if (strcmp(mnemonic, "OR")  == 0) return OP_OR;
    if (strcmp(mnemonic, "NOR") == 0) return OP_NOR;
    if (strcmp(mnemonic, "CMP") == 0) return OP_CMP;
    if (strcmp(mnemonic, "PUSH") == 0) return OP_PUSH;
    if (strcmp(mnemonic, "POP") == 0) return OP_POP;
    if (strcmp(mnemonic, "MW")  == 0) return OP_MW;
    if (strcmp(mnemonic, "LW")  == 0) return OP_LW;
    if (strcmp(mnemonic, "SW")  == 0) return OP_SW;
    if (strcmp(mnemonic, "LDA") == 0) return OP_LDA;
    if (strcmp(mnemonic, "SBB") == 0) return OP_SBB;
    if (strcmp(mnemonic, "JNZ") == 0) return OP_JNZ;
    if (strcmp(mnemonic, "INB") == 0) return OP_INB;
    if (strcmp(mnemonic, "OUTB") == 0) return OP_OUTB;

    return -1;
}

int get_register(char *reg) {
    if (reg[0] == 'R' && isdigit(reg[1])) {
        int n = atoi(reg + 1);
        if (n >= 0 && n <= 15) {
            return n;
        }
    }

    return -1;
}

int is_register(char *text) {
    return get_register(text) != -1;
}

int parse_number(char *text) {
    if (text[0] == '0' && text[1] == 'x') {
        return (int)strtol(text, NULL, 16);
    }

    return atoi(text);
}

void clean_line(char *line) {
    // Remove comments
    char *comment = strchr(line, ';');
    if (comment != NULL) {
        *comment = '\0';
    }

    // Replace commas with spaces
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == ',') {
            line[i] = ' ';
        }
    }
}

uint16_t assemble_line(char *line) {
    char mnemonic[32];
    char arg1[32];
    char arg2[32];

    mnemonic[0] = '\0';
    arg1[0] = '\0';
    arg2[0] = '\0';

    int count = sscanf(line, "%31s %31s %31s", mnemonic, arg1, arg2);

    if (count == 0) {
        return 0x0000;
    }

    if (strcmp(mnemonic, "HLT") == 0) {
        return 0xFFFF;
    }

    int opcode = get_opcode(mnemonic);

    if (opcode == -1) {
        printf("Unknown instruction: %s\n", mnemonic);
        exit(1);
    }

    uint16_t instruction = 0;

    instruction |= (opcode & 0xF) << 12;

    // Format:
    // [ opcode 4 ][ dest 4 ][ src 4 ][ mode/imm 4-ish simplified ]
    //
    // For this simple assembler:
    // register operand: mode = 0, src = register number
    // immediate operand: mode = 1, imm8 = number

    if (opcode == OP_PUSH) {
        if (is_register(arg1)) {
            int src = get_register(arg1);
            instruction |= (src & 0xF) << 4;
            instruction |= 0; // register mode
        } else {
            int imm = parse_number(arg1);
            instruction |= 1; // immediate mode
            instruction |= (imm & 0xFF);
        }

        return instruction;
    }

    if (opcode == OP_POP) {
        int dest = get_register(arg1);
        instruction |= (dest & 0xF) << 8;
        return instruction;
    }

    if (opcode == OP_JNZ) {
        int addr = parse_number(arg1);
        instruction |= 1;
        instruction |= (addr & 0xFF);
        return instruction;
    }

    if (opcode == OP_OUTB) {
        int port = parse_number(arg1);
        int reg = get_register(arg2);

        instruction |= (reg & 0xF) << 8;
        instruction |= 1;
        instruction |= (port & 0xFF);

        return instruction;
    }

    if (opcode == OP_INB) {
        int dest = get_register(arg1);
        int port = parse_number(arg2);

        instruction |= (dest & 0xF) << 8;
        instruction |= 1;
        instruction |= (port & 0xFF);

        return instruction;
    }

    // Normal two-argument instructions: ADD R1, R2 or MW R1, 5
    int dest = get_register(arg1);

    if (dest == -1) {
        printf("Invalid destination register: %s\n", arg1);
        exit(1);
    }

    instruction |= (dest & 0xF) << 8;

    if (is_register(arg2)) {
        int src = get_register(arg2);
        instruction |= (src & 0xF) << 4;
        instruction |= 0; // register mode
    } else {
        int imm = parse_number(arg2);
        instruction |= 1; // immediate mode
        instruction |= (imm & 0xFF);
    }

    return instruction;
}

int main(void) {
    FILE *input = fopen("program.asm", "r");
    FILE *output = fopen("program.bin", "w");

    if (input == NULL) {
        printf("Could not open program.asm\n");
        return 1;
    }

    if (output == NULL) {
        printf("Could not create program.bin\n");
        return 1;
    }

    char line[MAX_LINE];
    uint16_t program[MAX_PROGRAM];
    int program_size = 0;

    while (fgets(line, sizeof(line), input)) {
        clean_line(line);

        // Skip empty lines
        if (sscanf(line, "%*s") == EOF) {
            continue;
        }

        uint16_t machine_code = assemble_line(line);
        program[program_size++] = machine_code;
    }

    for (int i = 0; i < program_size; i++) {
        fprintf(output, "0x%04X\n", program[i]);
    }

    fclose(input);
    fclose(output);

    printf("Assembled %d instructions into program.bin\n", program_size);

    return 0;
}
