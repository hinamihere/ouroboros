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

void step(struct Machine* m, const uint16_t* program){
        uint16_t word = program[m->next_instruction++];

        int opcode   = word >> 12;
        int ring     = (word >> 8) & 15;
        int distance = word & 15;
        uint16_t x   = read_cell(&m->rings[RINGA], 0);

        switch (opcode) {
        case 0: turn(m, ring, distance); break;
        case 1: write_crossing(m, word & 0xfff); break;
        case 2: write_crossing(m, read_cell(&m->rings[ring], distance)); break;
        case 3: write_crossing(m, x + read_cell(&m->rings[ring], distance)); break;
        }
}
