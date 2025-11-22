#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "./constants.hpp"
#include "./frame-planner.hpp"
#include "./step-runner.hpp"

struct StepIntervals {
  uint32_t* data;
  int8_t* dir;
  size_t length;
  size_t capacity;
  void push(int32_t interval, int8_t dir_){
    if (length >= capacity) {
      if (capacity == 0) capacity++;
      capacity *= 2;
      data = (uint32_t*)realloc(data, capacity * sizeof(uint32_t));
      dir = (int8_t*)realloc(dir, capacity * sizeof(int8_t));
    }
    dir[length] = dir_;
    data[length] = interval;
    length++;
  }

  void reset(){
    length = 0;
    data = (uint32_t*)realloc(data, 0);
    dir = (int8_t*)realloc(dir, 0);
    capacity = 0;
  }
};

StepRunner step_runner;
StepIntervals intervals;

// StepIntervals simulate_isr(const int32_t stepper_pos_q48_16[], size_t frame_count) {
StepIntervals simulate_isr(const int32_t stepper_pos_q15_16[], size_t frame_count) {
  FramePlanner frame_planner; // in marlin, make this global so phase is preserved
  frame_planner.reset();
  FramePlan frame_plans[frame_count];
        
  for (size_t i = 0; i < frame_count; ++i) {
      int32_t target_q15_16 = stepper_pos_q15_16[i];
      frame_plans[i] = frame_planner.plan_frame(target_q15_16);
  }
  
  step_runner.init(frame_plans, frame_count);

  intervals.reset();
  
  int64_t step_count_actual = 0;
  uint32_t interval;
  while(1) {
    interval = step_runner.prime_next_step();
    if (interval == NEVER) break;
    step_count_actual += step_runner.dir_is_positive ? 1 : -1;
    intervals.push(interval, step_runner.dir_is_positive ? 1 : -1);
  }

  int32_t last_q15_16 = stepper_pos_q15_16[frame_count - 1];
  float step_count_target_min = (last_q15_16 - (1<<15))/(float)(1<<16);
  float step_count_target_max = (last_q15_16 + (1<<15))/(float)(1<<16);
  __CPROVER_assert(step_count_actual >= step_count_target_min, "error < -0.5 steps");
  __CPROVER_assert(step_count_actual <= step_count_target_max, "error > 0.5 steps");
  float target_step_count_float = (float)stepper_pos_q15_16[frame_count - 1]/(1<<16);


  printf("intervals.length \t\t\t: %zu\n", intervals.length);
  printf("actual step count \t\t: %lld\n", step_count_actual);
  printf("target_step_count \t\t: %.6f\n", target_step_count_float);

  return intervals;
}
