#include <stdio.h>
#include <stdint.h>
#include <assert.h>

#define RINGS 2
#define CELLS 16

#define RINGA 0
#define RINGB 1


struct Ring {
	uint16_t cells[CELLS];
	uint8_t crossing_cell_pos;
};

struct Machine {
	struct Ring rings[RINGS];
	// uint16_t crossing_cell; this is not needed because I can access it with rings[0]->crossing_cell_pos and rings[1]->crossing_cel_pos
	uint16_t next_instruction;
};

uint16_t read_cell(struct Ring* ring ,uint8_t distance){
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

int main(){
	uint16_t return_code = 0;
	struct Machine m = {0};
	return_code = read_cell(&m.rings[0],0);
	printf("%d\n", return_code);
	printf("writing crossing value to 10\n");
	return_code = write_crossing(&m, 10);
	printf("%d\n", return_code);
	return_code = read_cell(&m.rings[0], 0);
	printf("%d\n", return_code);
	assert(read_cell(&m.rings[RINGA],0) == read_cell(&m.rings[RINGB],0));	
	return 0;
}
