#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_TOKENS 8
#define MAX_TOKEN_LEN 64

typedef struct {
    char label[MAX_TOKEN_LEN];
    char mnemonic[MAX_TOKEN_LEN];
    char operands[3][MAX_TOKEN_LEN];
    int operand_count;
    int has_label;
    int is_empty;
} ParsedLine;

void trim(char *str) {
    int start = 0;
    while (isspace(str[start])) {
        start++;
    }

    int end = strlen(str) - 1;
    while (end >= start && isspace(str[end])) {
        end--;
    }

    int j = 0;
    for (int i = start; i <= end; i++) {
        str[j++] = str[i];
    }

    str[j] = '\0';
}

void remove_comment(char *line) {
    char *comment = strchr(line, ';');

    if (comment != NULL) {
        *comment = '\0';
    }
}

void normalize_line(char *line) {
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == ',' || line[i] == '\t') {
            line[i] = ' ';
        }
    }
}

ParsedLine parse_line(char *input) {
    ParsedLine parsed = {0};

    char line[256];
    strcpy(line, input);

    remove_comment(line);
    normalize_line(line);
    trim(line);

    if (strlen(line) == 0) {
        parsed.is_empty = 1;
        return parsed;
    }

    char *colon = strchr(line, ':');

    if (colon != NULL) {
        *colon = '\0';

        strcpy(parsed.label, line);
        trim(parsed.label);
        parsed.has_label = 1;

        char *after_label = colon + 1;
        trim(after_label);

        if (strlen(after_label) == 0) {
            return parsed;
        }

        strcpy(line, after_label);
    }

    char tokens[MAX_TOKENS][MAX_TOKEN_LEN];
    int token_count = 0;

    char *token = strtok(line, " ");

    while (token != NULL && token_count < MAX_TOKENS) {
        strcpy(tokens[token_count], token);
        token_count++;
        token = strtok(NULL, " ");
    }

    if (token_count == 0) {
        parsed.is_empty = 1;
        return parsed;
    }

    strcpy(parsed.mnemonic, tokens[0]);

    parsed.operand_count = token_count - 1;

    for (int i = 1; i < token_count; i++) {
        strcpy(parsed.operands[i - 1], tokens[i]);
    }

    return parsed;
}

int main(void) {
    char examples[][256] = {
        "MW R1, 5",
        "ADD R1, R2",
        "loop: ADD R1, 1",
        "JNZ loop",
        "OUTB 0, R1 ; print R1",
        "; full comment",
        "HLT"
    };

    for (int i = 0; i < 7; i++) {
        ParsedLine p = parse_line(examples[i]);

        printf("Line: %s\n", examples[i]);

        if (p.is_empty) {
            printf("  Empty/comment line\n\n");
            continue;
        }

        if (p.has_label) {
            printf("  Label: %s\n", p.label);
        }

        if (strlen(p.mnemonic) > 0) {
            printf("  Mnemonic: %s\n", p.mnemonic);
        }

        for (int j = 0; j < p.operand_count; j++) {
            printf("  Operand %d: %s\n", j + 1, p.operands[j]);
        }

        printf("\n");
    }

    return 0;
}
