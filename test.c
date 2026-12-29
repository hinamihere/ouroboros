#include <stdio.h>
#include <assert.h>
#include "vm.h"

int main(void){
        struct Machine m = {0};

        write_crossing(&m, 10);
        assert(read_cell(&m.rings[RINGA], 0) == 10);
        assert(read_cell(&m.rings[RINGB], 0) == 10);

        turn(&m, RINGA, 1);
        assert(read_cell(&m.rings[RINGA], 1) == 10);

	test_step();

        printf("all ok\n");
        return 0;
}

void test_step(){
static const uint16_t program[] = { 0x1005, 0x0001, 0x1003, 0x3001 };
struct Machine m = {0};
int i;

for (i = 0; i < 4; i++)
        step(&m, program);

assert(read_cell(&m.rings[RINGA], 0) == 8);
}
