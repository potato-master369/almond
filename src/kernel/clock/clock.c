// clock.c
// ---------------------
// Handle clock

#include "clock.h"
#include "../kernel_types.h"
#include "helpers/datasrct.h"
#include "mmu/kmalloc.h"
#include "messaging/messaging.h"
#include "panic.h"

// drivers
#include "drv/rtc.h"
#include "drv/pit.h"

almond_ktime_t ctime;
bool_t ktime_callback_dirty; // ALWAYS check this before performing operations on ktime_callbacks;
static kvector_t *ktime_callbacks;

// returns the 64-bit UNIX time of startup
int64_t clock_init(void) {
  int res;
  ktime_callbacks = datasrct_kvector_new(3, &res);
  if (res != D_RSUCCESS) {
    message_send_message("ERROR:clock: could not init callback vector; halt\n");
    panic_printa(0xD0CA, "CLOCK_VECTOR_FAIL");
  }
  ktime_callback_dirty = false;
  int64_t unixtime;
  rtc_read_clock(&unixtime);
  pit_init();
  return unixtime;
}

// close enough
uint32_t clock_get_ms_since_boot(void) {
  return pit_get_ms();
}

// busy wait for the given number of milliseconds
void clock_wait_ms(uint32_t ms) {
  uint32_t start = pit_get_ms();
  while ((uint32_t)(pit_get_ms() - start) < ms) {
    __asm__ __volatile__("pause");
  }
}

kvector_t *clock_get_ckv(void) {
  return ktime_callbacks;
}

int clock_append_callback(size_t ms, almond_ktime_callback_t f) {
  int res;
  almond_ktime_c_t *x = kmalloc(sizeof(almond_ktime_c_t));
  if (ktime_callback_dirty)
	  return 255;
  ktime_callback_dirty = true;
  x->f = f;
  x->ms = ms;
  x->next_run = clock_get_ms_since_boot() + x->ms;
  datasrct_kvector_push_back(ktime_callbacks, (void*)x, &res); // remember to free
  ktime_callback_dirty = false;
  return res;
}

int clock_remove_callback(almond_ktime_callback_t f) {
  int res;
  if (ktime_callback_dirty)
	  return 255;
  ktime_callback_dirty = true;
  for (int i = 0; i < ktime_callbacks->size; ++i) {
    almond_ktime_c_t *x = KTIME_CALLBACK(ktime_callbacks->data[i]);
    if (x->f == f) {
      kfree(ktime_callbacks->data[i]);
      ktime_callbacks->data[i] = NULL;
      datasrct_kvector_remove(ktime_callbacks, i, &res);
      break;
    }
    if (i == ktime_callbacks->size - 1)
	    return D_EOPERATION;
  }
  ktime_callback_dirty = false;
  return res;
}
