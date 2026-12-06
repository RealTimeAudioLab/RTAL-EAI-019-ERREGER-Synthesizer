#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
// Call init on Core 1 before sy_set_cpu2(rtal_cpu2_run,rtal_cpu2_wait).
int rtal_cpu2_init(void);
int rtal_cpu2_run(void (*fn)(uint32_t), uint32_t arg);
int rtal_cpu2_wait(void);
uint32_t rtal_cpu2_overruns(void);
uint32_t rtal_cpu2_jobs(void);
#ifdef __cplusplus
}
#endif
