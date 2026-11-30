#ifndef K_CLOCK_H
#define K_CLOCK_H
#include "../kernel_types.h"
#include "helpers/datasrct.h"

typedef uint64_t almond_ktime_t; // UNIX time; seconds since epoch of Jan 1, 1970
typedef bool_t (*almond_ktime_callback_t)(void);
typedef struct {
  almond_ktime_callback_t f;
  almond_ktime_t next_run;
  size_t ms;
} almond_ktime_c_t;
int64_t clock_init(void);
uint32_t clock_get_ms_since_boot(void);
void clock_wait_ms(uint32_t ms);
#define KTIME_CALLBACK(a) ((almond_ktime_c_t*)(a)) // static cast macro
// CKV functions
kvector_t *clock_get_ckv(void);
int clock_append_callback(size_t ms, almond_ktime_callback_t f);
int clock_remove_callback(almond_ktime_callback_t f);
#endif
