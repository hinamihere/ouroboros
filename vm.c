#include <assert.h>
#include "vm.h"


//TODO:fix step, currently it could run a code like 0x0601 that would try to turn ring 6 but there is no such thing 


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

int step(struct Machine* m, const uint16_t* program){
	uint16_t word = program[m->next_instruction++];

	int opcode   = word >> 12;
	int ring     = (word >> 8) & 15;
	int distance = word & 15;
	uint16_t x   = read_cell(&m->rings[RINGA], 0);
	uint16_t value = read_cell(&m->rings[ring & 1], distance);

	int number = word & 0xfff;
	if (number > 2047){
		number -= 4096;
	}

	switch (opcode) {
		case 0: turn(m, ring, distance); break;
		case 1: write_crossing(m, number); break;
		case 2: write_crossing(m, value); break;                               /* get */
		case 3: write_crossing(m, x + value); break;                           /* add */
		case 4: write_crossing(m, x - value); break;                           /* sub */
		case 5: write_crossing(m, (uint32_t)x * value); break;                 /* mul */
		case 6: write_crossing(m, value ? x / value : 0); break;               /* div */
		case 7: write_crossing(m, x & value); break;                           /* and */
		case 8: write_crossing(m, (int16_t)x < (int16_t)value); break;         /* lt  */
		case 9: m->next_instruction += number; break;			       /* jmp */
		case 10: if (x) m->next_instruction += number; break;		       /* jnz */
		case 11:							       /* call */
				 turn(m, RINGB, 1);
				 write_crossing(m, m->next_instruction);
				 m->next_instruction += number;
				 break;
		case 12:							       /* ret */
				 m->next_instruction = x;
				 turn(m, RINGB, -1);
				 break;
		case 13: turn(m, RINGB, 1); return SENT;        /* send */
		case 14: return WAITING;                        /* wait */
		default: return STOP;                           /* not an instruction yet */

	}
	return OK;
}

void receive(struct Machine* m, uint16_t message){
        turn(m, RINGA, 1);
        write_crossing(m, message);
}
