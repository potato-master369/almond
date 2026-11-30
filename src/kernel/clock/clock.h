#ifndef K_CLOCK_H
#define K_CLOCK_H
#include "../kernel_types.h"

typedef uint64_t almond_ktime_t; // UNIX time; seconds since epoch of Jan 1, 1970
typedef bool_t (*almond_ktime_callback_t)(void);
typedef struct almond_ktime_callback {
  almond_ktime_callback_t f;
  uint32_t next_run;
  uint32_t ms;
  struct almond_ktime_callback *retired_next;
} almond_ktime_c_t;
int64_t clock_init(void);
uint32_t clock_get_ms_since_boot(void);
void clock_wait_ms(uint32_t ms);
#define KTIME_CALLBACK(a) ((almond_ktime_c_t*)(a)) // static cast macro
// Called by the PIT interrupt handler; callbacks must be short and nonblocking.
void clock_dispatch_callbacks(uint32_t now_ms);
int clock_append_callback(size_t ms, almond_ktime_callback_t f);
int clock_remove_callback(almond_ktime_callback_t f);
#endif
