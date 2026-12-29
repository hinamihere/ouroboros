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

        printf("all ok\n");
        return 0;
}
