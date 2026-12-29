#include <stdio.h>
#include "vm.h"
int main(void){
        static const uint16_t program[] = {
        0x1000, 0x0001, 0x2001, 0xf00b, 0xa002, 0xe000, 0x9ffe,
        0xd000, 0x2001, 0x3f01, 0x9ff6,
        'h', 'e', 'l', 'l', 'o', 10, 0        };
        struct Machine m = {0};
        int key;

        for (;;) {
                switch (step(&m, program, sizeof(program) / sizeof(program[0]))) {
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
