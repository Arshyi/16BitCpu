// labels.c-style backbone

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_LABELS 256
#define MAX_LABEL_NAME 64

typedef struct {
    char name[MAX_LABEL_NAME];
    int address;
} Label;

Label labels[MAX_LABELS];
int label_count = 0;

void add_label(const char *name, int address) {
    if (label_count >= MAX_LABELS) {
        printf("Too many labels\n");
        exit(1);
    }

    strcpy(labels[label_count].name, name);
    labels[label_count].address = address;
    label_count++;
}

int find_label(const char *name) {
    for (int i = 0; i < label_count; i++) {
        if (strcmp(labels[i].name, name) == 0) {
            return labels[i].address;
        }
    }

    return -1;
}
