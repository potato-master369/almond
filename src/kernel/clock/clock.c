// clock.c
// ---------------------
// Kernel clock and periodic callbacks.

#include "clock.h"
#include "drv/rtc.h"
#include "drv/pit.h"
#include "helpers/datasrct.h"
#include "mmu/kmalloc.h"
#include "messaging/messaging.h"
#include "panic.h"

almond_ktime_t ctime;
static kvector_t *ktime_callbacks;
static almond_ktime_c_t *retired_callbacks;
static bool_t ktime_callback_dispatching;

static inline uint32_t irq_save(void) {
  uint32_t flags;
  __asm__ volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
  return flags;
}

static inline void irq_restore(uint32_t flags) {
  __asm__ volatile("pushl %0; popfl" : : "rm"(flags) : "memory", "cc");
}

static void clock_reclaim_retired_locked(void) {
  almond_ktime_c_t *callback = retired_callbacks;
  while (callback) {
    almond_ktime_c_t *next = callback->retired_next;
    kfree(callback);
    callback = next;
  }
  retired_callbacks = NULL;
}

// Returns the 64-bit UNIX time of startup.
int64_t clock_init(void) {
  int res;
  int64_t unixtime;

  ktime_callbacks = datasrct_kvector_new(3, &res);
  if (!ktime_callbacks || res != D_RSUCCESS) {
    message_send_message(MESSAGING_L_ERROR, "ERROR:clock: could not init callback vector; halt\n");
    panic_printa(0xD0CA, "CLOCK_VECTOR_FAIL");
  }
  retired_callbacks = NULL;
  ktime_callback_dispatching = false;

  rtc_read_clock(&unixtime);
  pit_init();
  return unixtime;
}

// Close enough.
uint32_t clock_get_ms_since_boot(void) {
  return pit_get_ms();
}

// Busy wait for the given number of milliseconds.
void clock_wait_ms(uint32_t ms) {
  uint32_t start = clock_get_ms_since_boot();
  while ((uint32_t)(clock_get_ms_since_boot() - start) < ms) {
    __asm__ __volatile__("pause");
  }
}

int clock_append_callback(size_t ms, almond_ktime_callback_t f) {
  almond_ktime_c_t *callback;
  uint32_t flags;
  int res;

  if (!f || ms == 0 || ms > 0x7FFFFFFFu || !ktime_callbacks)
    return D_EOPERATION;

  // Do not allocate from a callback running in IRQ context. Dispatch callbacks
  // are intentionally short and may not alter the callback list.
  flags = irq_save();
  if (ktime_callback_dispatching) {
    irq_restore(flags);
    return D_EOPERATION;
  }
  clock_reclaim_retired_locked();
  irq_restore(flags);

  callback = kmalloc(sizeof(*callback));
  if (!callback)
    return D_EKMALLOC_FAIL;

  flags = irq_save();
  if (ktime_callback_dispatching || !ktime_callbacks) {
    irq_restore(flags);
    kfree(callback);
    return D_EOPERATION;
  }

  callback->f = f;
  callback->ms = (uint32_t)ms;
  callback->next_run = pit_get_ms() + (uint32_t)ms;
  callback->retired_next = NULL;
  datasrct_kvector_push_back(ktime_callbacks, callback, &res);
  irq_restore(flags);

  if (res != D_RSUCCESS)
    kfree(callback);
  return res;
}

int clock_remove_callback(almond_ktime_callback_t f) {
  uint32_t flags;
  int res = D_EOPERATION;

  if (!f || !ktime_callbacks)
    return D_EOPERATION;

  flags = irq_save();
  if (ktime_callback_dispatching) {
    irq_restore(flags);
    return D_EOPERATION;
  }
  clock_reclaim_retired_locked();

  for (size_t i = 0; i < ktime_callbacks->size; ++i) {
    almond_ktime_c_t *callback = KTIME_CALLBACK(ktime_callbacks->data[i]);
    if (callback && callback->f == f) {
      datasrct_kvector_remove(ktime_callbacks, i, &res);
      if (res == D_RSUCCESS)
        kfree(callback);
      break;
    }
  }

  irq_restore(flags);
  return res;
}

void clock_dispatch_callbacks(uint32_t now_ms) {
  uint32_t flags = irq_save();

  if (!ktime_callbacks || ktime_callback_dispatching) {
    irq_restore(flags);
    return;
  }

  ktime_callback_dispatching = true;
  for (size_t i = 0; i < ktime_callbacks->size;) {
    almond_ktime_c_t *callback = KTIME_CALLBACK(ktime_callbacks->data[i]);
    uint32_t elapsed;

    if (!callback) {
      ++i;
      continue;
    }

    elapsed = now_ms - callback->next_run;
    if ((int32_t)elapsed < 0) {
      ++i;
      continue;
    }

    // Run at most once per PIT tick. Advance by whole intervals so a delayed
    // tick does not cause callback drift or a burst of catch-up invocations.
    callback->next_run += (elapsed / callback->ms + 1u) * callback->ms;
    if (!callback->f()) {
      int res;
      datasrct_kvector_remove(ktime_callbacks, i, &res);
      if (res == D_RSUCCESS) {
        callback->retired_next = retired_callbacks;
        retired_callbacks = callback;
      } else {
        ++i;
      }
      continue;
    }
    ++i;
  }
  ktime_callback_dispatching = false;

  irq_restore(flags);
}
