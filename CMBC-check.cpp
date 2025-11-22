#include <stddef.h>
#include <stdint.h>

#define CPP_PROVER
#include "isr_simulator.hpp"

// CBMC nondeterministic generators
extern size_t nondet_size_t(void);
extern int32_t nondet_int32_t(void);
extern uint32_t nondet_uint32_t(void);
extern uint16_t nondet_uint16_t(void);

// unwind is limited by the step execution while loop. it needs as many iterations as maxpos, so unwind = maxpos+1

#define MAX_POS 2
#define MIN_POS -2

void reduce_precision_for_proof(int32_t in, uint32_t from_q){
    uint32_t to_q = 3;
    // making inputs multiples of 1/2^to_q bounds space a lot without invalidating the proof
    uint32_t mask =((1u << (from_q - to_q)) - 1);
    union { int32_t signed_in; uint32_t unsigned_in; } v;
    v.signed_in = in;
    __CPROVER_assume((v.unsigned_in & mask) == 0);
}

void prove_planner(void) {
    FramePlanner frame_planner;
    int32_t target_q15_16   = nondet_int32_t();
    frame_planner.current_steps_q15_16 = nondet_int32_t();
    
    reduce_precision_for_proof(target_q15_16, 16);
    reduce_precision_for_proof(frame_planner.current_steps_q15_16, 16);

    __CPROVER_assume(frame_planner.current_steps_q15_16 <= MAX_POS);
    __CPROVER_assume(frame_planner.current_steps_q15_16 >= MIN_POS);
    __CPROVER_assume(target_q15_16 <= MAX_POS<<16);
    __CPROVER_assume(target_q15_16 >= -((-MIN_POS)<<16));

    FramePlan planned = frame_planner.plan_frame(target_q15_16);  
}

const uint32_t MAX_STEPS = 4; 
#define FRAMES 3 // enough for 2 non zero phases

void prove_everything(void) {
    size_t frame_count = FRAMES;

    int32_t stepper_pos_q15_16[FRAMES];
    uint32_t total_steps_q16_16 = 0;

    int32_t prev = 0;
    for (size_t i = 0; i < frame_count; i++) {
        int32_t pos_q15_16 = nondet_int32_t();
        __CPROVER_assume(pos_q15_16 >= -(-MIN_POS<<16));
        __CPROVER_assume(pos_q15_16 <= (MAX_POS<<16));
        reduce_precision_for_proof(pos_q15_16, 16);
        stepper_pos_q15_16[i] = pos_q15_16;
        total_steps_q16_16 += abs(pos_q15_16 - prev);
        prev = pos_q15_16;
    }
    __CPROVER_assume(total_steps_q16_16 < (MAX_STEPS << 16));
    
    float _target_pos[FRAMES];
    for (size_t i = 0; i < frame_count; i++) {
        _target_pos[i] = (float)stepper_pos_q15_16[i] / (1<<16);
        __CPROVER_assert(_target_pos[i] == _target_pos[i], "_target_pos"); // counterexamples
    }
    simulate_isr(stepper_pos_q15_16, frame_count);
}

int main(void) {
    prove_planner();
    prove_everything();
}
