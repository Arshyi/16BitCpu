#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_VARS 16
#define MAX_NAME 32
#define MAX_LINE 256

typedef struct {
    char name[MAX_NAME];
    int reg;
} Variable;

Variable vars[MAX_VARS];
int var_count = 0;
int next_reg = 1; // R0 reserved, start at R1

int find_var(const char *name) {
    for (int i = 0; i < var_count; i++) {
        if (strcmp(vars[i].name, name) == 0) {
            return vars[i].reg;
        }
    }
    return -1;
}

int create_var(const char *name) {
    if (var_count >= MAX_VARS || next_reg > 15) {
        printf("Too many variables\n");
        exit(1);
    }

    strcpy(vars[var_count].name, name);
    vars[var_count].reg = next_reg;

    var_count++;
    return next_reg++;
}

int is_number(const char *s) {
    if (*s == '\0') return 0;

    for (int i = 0; s[i] != '\0'; i++) {
        if (!isdigit(s[i])) return 0;
    }

    return 1;
}

void trim_newline(char *s) {
    s[strcspn(s, "\n")] = '\0';
}

void compile_let(char *line, FILE *out) {
    char keyword[32];
    char name[32];
    char equals[8];
    char value[32];

    sscanf(line, "%31s %31s %7s %31s", keyword, name, equals, value);

    int reg = find_var(name);

    if (reg == -1) {
        reg = create_var(name);
    }

    if (is_number(value)) {
        fprintf(out, "MW R%d, %s\n", reg, value);
    } else {
        int source_reg = find_var(value);

        if (source_reg == -1) {
            printf("Unknown variable: %s\n", value);
            exit(1);
        }

        fprintf(out, "MW R%d, R%d\n", reg, source_reg);
    }
}

void compile_print(char *line, FILE *out) {
    char keyword[32];
    char left[32];
    char op[8];
    char right[32];

    int count = sscanf(line, "%31s %31s %7s %31s", keyword, left, op, right);

    int left_reg = find_var(left);

    if (left_reg == -1) {
        printf("Unknown variable: %s\n", left);
        exit(1);
    }

    if (count == 2) {
        fprintf(out, "OUTB 0, R%d\n", left_reg);
        return;
    }

    if (strcmp(op, "+") == 0) {
        if (is_number(right)) {
            fprintf(out, "ADD R%d, %s\n", left_reg, right);
        } else {
            int right_reg = find_var(right);

            if (right_reg == -1) {
                printf("Unknown variable: %s\n", right);
                exit(1);
            }

            fprintf(out, "ADD R%d, R%d\n", left_reg, right_reg);
        }

        fprintf(out, "OUTB 0, R%d\n", left_reg);
    } else {
        printf("Unsupported operator: %s\n", op);
        exit(1);
    }
}

void compile_line(char *line, FILE *out) {
    trim_newline(line);

    if (strlen(line) == 0) {
        return;
    }

    if (strncmp(line, "let ", 4) == 0) {
        compile_let(line, out);
    } else if (strncmp(line, "print ", 6) == 0) {
        compile_print(line, out);
    } else {
        printf("Unknown statement: %s\n", line);
        exit(1);
    }
}

int main(void) {
    FILE *input = fopen("program.tiny", "r");
    FILE *output = fopen("program.asm", "w");

    if (input == NULL) {
        printf("Could not open program.tiny\n");
        return 1;
    }

    if (output == NULL) {
        printf("Could not create program.asm\n");
        return 1;
    }

    char line[MAX_LINE];

    while (fgets(line, sizeof(line), input)) {
        compile_line(line, output);
    }

    fprintf(output, "HLT\n");

    fclose(input);
    fclose(output);

    printf("Compiled program.tiny into program.asm\n");

    return 0;
}
