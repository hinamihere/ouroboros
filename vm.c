#include <assert.h>
#include "vm.h"

uint16_t read_cell(struct Ring* ring, uint8_t distance){
        return ring->cells[(ring->crossing_cell_pos + distance) & (CELLS - 1)];
}

uint16_t write_crossing(struct Machine* machine, uint16_t value){
        machine->rings[RINGA].cells[machine->rings[RINGA].crossing_cell_pos] = value;
        machine->rings[RINGB].cells[machine->rings[RINGB].crossing_cell_pos] = value;
        return value;
}

void turn(struct Machine* machine, int ring, int steps){
        struct Ring* r = &machine->rings[ring];

        r->crossing_cell_pos = (r->crossing_cell_pos - steps) & (CELLS - 1);
        write_crossing(machine, read_cell(r, 0));

        assert(read_cell(&machine->rings[RINGA], 0) == read_cell(&machine->rings[RINGB], 0));
}
