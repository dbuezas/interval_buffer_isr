#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "./constants.hpp"

struct FramePlan {
  uint16_t first_interval_q11_5;
  uint16_t interval_q11_5;
  bool dir_is_positive;
};

inline uint32_t a_times_b_shift_16(uint32_t a, uint32_t b){
    // uint64-free equivalent of: ((uint64_t)a * b) >> 16
    uint32_t hi = a >> 16;
    uint32_t lo = a & 0xFFFFu;
    uint32_t hi_prod = hi * (uint32_t)b;
    uint32_t lo_prod = lo * (uint32_t)b;
    uint32_t r = hi_prod + (lo_prod >> 16);
    __CPROVER_assert(r == ((uint64_t)a * b) >> 16, "mul64 free math is correct");
    return r;
}
#define HALF_PHASE_OFFSET (1<<15)

void printq(const char *str, int64_t n, uint16_t q) {
    printf("%s: %.16f (%d)\n", str, (double)n / (double)(1u << q),n);
}

#define TIMER_TICKS_PER_FRAME_q5 (TIMER_TICKS_PER_FRAME << 5)
struct FramePlanner {
    int32_t current_steps_q15_16 = 0;
    void reset() {
        current_steps_q15_16 = 0;
    };

    FramePlan plan_frame(int32_t target_q15_16) {
        FramePlan planned_entry;
        bool new_dir = target_q15_16 >= current_steps_q15_16;
        planned_entry.dir_is_positive = new_dir;
        
        // HALF_PHASE_OFFSET makes steps at .5 crossings instead of integers to center the error
        int32_t offset_current_steps_q15_16 = current_steps_q15_16 + HALF_PHASE_OFFSET;
        int32_t offset_target_q15_16 = target_q15_16 + HALF_PHASE_OFFSET;

        current_steps_q15_16 = target_q15_16;

        uint32_t delta_q16_16 = abs(offset_target_q15_16 - offset_current_steps_q15_16);
        __CPROVER_assert(delta_q16_16 < (TIMER_TICKS_PER_FRAME << 16), "delta_q16_16 out of range");

        uint32_t curr_phase_q1_16 = offset_current_steps_q15_16 & 0xFFFF;
        uint32_t next_phase_q1_16 = offset_target_q15_16 & 0xFFFF;
        
        if (!new_dir) {
            // when going backwards, the phase is 1-phase (thanks oliof).
            curr_phase_q1_16 = (1<<16) - curr_phase_q1_16;
            next_phase_q1_16 = (1<<16) - next_phase_q1_16;
        }
        // When going e.g from 0.6 to 1.0, the delta is not a whole step, but the phase overflow indicates a step.
        uint32_t carry = curr_phase_q1_16 > next_phase_q1_16;
        
        // steps_to_make = integer steps + potential fraction crossing an integer
        uint16_t steps_to_make = (delta_q16_16 >> 16) + carry;
        
        if (steps_to_make == 0) {
            planned_entry.first_interval_q11_5 = NEVER;
            planned_entry.interval_q11_5       = NEVER;
            return planned_entry;
        }
        
        uint32_t interval_q27_5 = ((uint32_t)TIMER_TICKS_PER_FRAME << 21) / delta_q16_16;

        uint32_t current_frame_phase_q27_5 = a_times_b_shift_16(interval_q27_5, curr_phase_q1_16);
        uint16_t first_interval_q11_5 = interval_q27_5 - current_frame_phase_q27_5;

        // The calculation of interval_q27_5 may undershoot its value by a fraction due to integer (floor) division.
        // This small fractional error can ocasionally make a spurious step fit inside this frame.
        // To avoid that corner case, the first interval is incremented just enough for it to not fit.
        int32_t tick_of_spurious_step_q27_5 = first_interval_q11_5 + interval_q27_5 * steps_to_make;
        if (tick_of_spurious_step_q27_5 <= TIMER_TICKS_PER_FRAME_q5) {
            first_interval_q11_5 += TIMER_TICKS_PER_FRAME_q5 - tick_of_spurious_step_q27_5 + 1;
        }

        planned_entry.first_interval_q11_5 = first_interval_q11_5;
        planned_entry.interval_q11_5       = interval_q27_5 < NEVER ? interval_q27_5: NEVER;


        uint32_t _steps_it_will_actually_make = (first_interval_q11_5 <= TIMER_TICKS_PER_FRAME_q5);
        if (_steps_it_will_actually_make) _steps_it_will_actually_make += (TIMER_TICKS_PER_FRAME_q5 - first_interval_q11_5) / interval_q27_5;
        __CPROVER_assert(_steps_it_will_actually_make == steps_to_make, "makes the correct number of steps in frame");

        return planned_entry;
    };
};


