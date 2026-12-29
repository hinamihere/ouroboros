#include <stdio.h>
#include <assert.h>
#include "vm.h"

void test_step(void);
void test_maths(void);
void test_call(void);

int main(void){
	struct Machine m = {0};

	write_crossing(&m, 10);
	assert(read_cell(&m.rings[RINGA], 0) == 10);
	assert(read_cell(&m.rings[RINGB], 0) == 10);

	turn(&m, RINGA, 1);
	assert(read_cell(&m.rings[RINGA], 1) == 10);

	test_step();
	test_maths();
	test_call();
	printf("all ok\n");
	return 0;
}

void test_step(void){
	static const uint16_t program[] = { 0x1005, 0x0001, 0x1003, 0x3001 };
	struct Machine m = {0};
	int i;

	for (i = 0; i < 4; i++)
		step(&m, program, sizeof(program) / sizeof(program[0]));

	assert(read_cell(&m.rings[RINGA], 0) == 8);
}

uint16_t calc(int opcode, uint16_t x, uint16_t value){
	struct Machine m = {0};
	uint16_t program[1];

	write_crossing(&m, value);
	turn(&m, RINGA, 1);             /* value is now in a:1 */
	write_crossing(&m, x);

	program[0] = (opcode << 12) | 1;        /* opcode a:1 */
	step(&m, program, sizeof(program) / sizeof(program[0]));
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

void test_call(void){
        static const uint16_t program[] = {
                0x1015,         /*  0  lit 21                    */
                0xb001,         /*  1  call double (+1)          */
                0x0000,         /*  2  we come back here         */

                0x0001,         /*  3  turn a, 1   keep the way back in a:1 */
                0x2101,         /*  4  get b:1     the 21        */
                0x3101,         /*  5  add b:1     now 42        */
                0x010f,         /*  6  turn b, -1                */
                0x210f,         /*  7  get b:15    put 42        */
                0x0101,         /*  8  turn b, 1   into b:1      */
                0x000f,         /*  9  turn a, -1  the way back returns to x */
                0xc000          /* 10  ret                       */
        };
        struct Machine m = {0};
        int steps = 0;

        while (m.next_instruction != 2) {
                step(&m, program, sizeof(program) / sizeof(program[0]));
                steps++;
                assert(steps < 100); 
	}

        assert(read_cell(&m.rings[RINGA], 0) == 42);
        printf("call: ok\n");
}
