#ifndef VM_H
#define VM_H

#include <stdint.h>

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
        uint16_t next_instruction;
};

enum { STOP, OK, SENT, WAITING };

uint16_t read_cell(struct Ring* ring, uint8_t distance);
uint16_t write_crossing(struct Machine* machine, uint16_t value);
void turn(struct Machine* machine, int ring, int steps);
int step(struct Machine* machine, const uint16_t* program, uint32_t length);
void receive(struct Machine* m, uint16_t message);

#endif 
