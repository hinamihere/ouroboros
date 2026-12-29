#include <stdio.h>
#include <assert.h>
#include "vm.h"

void test_step(void);
void test_maths(void);

int main(void){
	struct Machine m = {0};

	write_crossing(&m, 10);
	assert(read_cell(&m.rings[RINGA], 0) == 10);
	assert(read_cell(&m.rings[RINGB], 0) == 10);

	turn(&m, RINGA, 1);
	assert(read_cell(&m.rings[RINGA], 1) == 10);

	test_step();
	test_maths();
	printf("all ok\n");
	return 0;
}

void test_step(void){
	static const uint16_t program[] = { 0x1005, 0x0001, 0x1003, 0x3001 };
	struct Machine m = {0};
	int i;

	for (i = 0; i < 4; i++)
		step(&m, program);

	assert(read_cell(&m.rings[RINGA], 0) == 8);
}

uint16_t calc(int opcode, uint16_t x, uint16_t value){
	struct Machine m = {0};
	uint16_t program[1];

	write_crossing(&m, value);
	turn(&m, RINGA, 1);             /* value is now in a:1 */
	write_crossing(&m, x);

	program[0] = (opcode << 12) | 1;        /* opcode a:1 */
	step(&m, program);
	return read_cell(&m.rings[RINGA], 0);
}

void test_maths(void){
	assert(calc(3, 5, 3) == 8);             /* add */
	assert(calc(3, 65535, 1) == 0);         /* add wraps */

	assert(calc(4, 5, 3) == 2);             /* sub */
	assert(calc(4, 3, 5) == 65534);         /* sub wraps: this is -2 */

	assert(calc(5, 5, 3) == 15);            /* mul */
	assert(calc(5, 65535, 65535) == 1);     /* mul: the uint32_t one */

	assert(calc(6, 17, 5) == 3);            /* div */
	assert(calc(6, 17, 0) == 0);            /* div by 0 */

	assert(calc(7, 6, 3) == 2);             /* and: 110 & 011 = 010 */

	assert(calc(8, 3, 5) == 1);             /* lt */
	assert(calc(8, 5, 3) == 0);
	assert(calc(8, 65535, 1) == 1);         /* lt: -1 < 1, the int16_t one */

	printf("maths: ok\n");
}
