#pragma once

#define TIMER_TICKS_PER_FRAME 2000u
#define NEVER 0xFFFFu

#if defined(__INTELLISENSE__) || !defined(CPP_PROVER)
  #define __CPROVER_assume(x) if (!(x)) printf("VIOLATED ASSUME\n");
  #define __CPROVER_assert(x, y) if (!(x)) printf("VIOLATED ASSERT: %s\n", y);

#endif