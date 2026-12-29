#include <stdio.h>
#include <stdint.h>

#define RINGS 2
#define CELLS 16


struct Ring {
	uint16_t cells[CELLS];
	uint8_t crossing_cell_pos;
};

struct Machine {
	struct Ring rings[RINGS];
	// uint16_t crossing_cell; this is not needed because I can access it with rings[0]->crossing_cell_pos and rings[1]->crossing_cel_pos
	uint16_t next_instruction;
};

//ring is 0 or 1
uint16_t read_cell(struct Ring* ring ,uint8_t distance){
	return ring->cells[(ring->crossing_cell_pos + distance) & (CELLS - 1)];
}

int main(){
	struct Machine m = {0};
	uint16_t value = read_cell(&m.rings[0],0);
	printf("%d", value);
	return 0;
}
