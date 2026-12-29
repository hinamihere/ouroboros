#include <stdio.h>
#include "vm.h"

#define MAX_PROGRAM 16384

static uint16_t program[MAX_PROGRAM];

static uint32_t load_program(const char* path){
        FILE* f = fopen(path, "rb");
        uint32_t length = 0;
        int low, high;

        if (!f)
                return 0;
        while (length < MAX_PROGRAM && (low = getc(f)) != EOF && (high = getc(f)) != EOF)
                program[length++] = low | (high << 8);
        fclose(f);
        return length;
}

int main(int argc, char** argv){
        struct Machine m = {0};
        uint32_t length;
        int key;

        if (argc != 2) {
                fprintf(stderr, "usage: %s program.rom\n", argv[0]);
                return 1;
        }
        length = load_program(argv[1]);
        if (length == 0) {
                fprintf(stderr, "can't read %s\n", argv[1]);
                return 1;
        }

        for (;;) {
                switch (step(&m, program, length)) {
                case OK:
                        break;
                case SENT:
                        putchar(read_cell(&m.rings[RINGB], 1));
                        break;
                case WAITING:
                        key = getchar();
                        if (key == EOF)
                                return 0;
                        receive(&m, key);
                        break;
                case STOP:
                        fprintf(stderr, "stopped at %d\n", m.next_instruction - 1);
                        return 1;
                }
        }
}

