#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "./constants.hpp"
#include "./frame-planner.hpp"

struct StepRunner {
  uint32_t ticks_left_in_frame_q27_5;
  uint32_t ticks_to_next_step_q27_5;
  uint32_t interval_q27_5;
  int dir_is_positive;
  const FramePlan* planned;
  size_t planned_count;
  size_t frame_index;
  void init(FramePlan* frame_plan, size_t frame_count) {
    ticks_left_in_frame_q27_5 = 0u;
    ticks_to_next_step_q27_5 = NEVER;
    interval_q27_5 = NEVER;
    planned = frame_plan;
    planned_count = frame_count;
    frame_index = 0u;
  }
  int has_frames(void) {
    return frame_index < planned_count;
  }
  FramePlan dequeue_frame(void) {
    return planned[frame_index++];
  }
  uint32_t prime_next_step(void) {
    uint32_t ticks_to_wait = 0u;
    bool step_found = false;

    while (!step_found) {
      if (ticks_to_next_step_q27_5 > ticks_left_in_frame_q27_5) {
        // frame ends before next step
        if (!has_frames()) return NEVER;
        
        uint32_t wait = ticks_left_in_frame_q27_5 >> 5;
        ticks_to_wait += wait;
        ticks_left_in_frame_q27_5 -= wait << 5;

        FramePlan next = dequeue_frame();
        dir_is_positive = next.dir_is_positive;
        interval_q27_5 = next.interval_q11_5;
        ticks_to_next_step_q27_5 = ticks_left_in_frame_q27_5 + next.first_interval_q11_5;
        ticks_left_in_frame_q27_5 += (uint32_t)TIMER_TICKS_PER_FRAME << 5;
      } else {
        // step happens before frame end
        uint32_t wait = ticks_to_next_step_q27_5 >> 5;
        ticks_to_wait += wait;
        ticks_left_in_frame_q27_5 -= wait << 5;
        ticks_to_next_step_q27_5 -= wait << 5;
        step_found = true;
        ticks_to_next_step_q27_5 += interval_q27_5; // prime for next step
      }
    }
    return ticks_to_wait;
  }


  int should_step(void) {
    return ticks_to_next_step_q27_5 < (1u << 5);
  }
};
