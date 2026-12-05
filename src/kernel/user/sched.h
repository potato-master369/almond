#ifndef USER_SCHED_H
#define USER_SCHED_H
#include "kernel_types.h"

enum {
  A_SCHED_STATE_RUNNING = 0,
  A_SCHED_STATE_BLOCKED,
  A_SCHED_STATE_STOPED,
  A_SCHED_STATE_IO_BLOCK
};

struct __attribute__((packed, aligned(16))) thread_control_block {
  uint32_t pid;
  void *esp;
  void *stack_base;
  void *esp0;
  void *cr3;
  struct thread_control_block *next;
  uint32_t time_used;
  uint8_t state;
  // Extended FPU fields
  bool_t has_used_fpu;
  uint8_t fpu_state[512] __attribute__((aligned(16)));
};

struct tss_entry {
  uint32_t prev_tss;

  uint32_t esp0;
  uint32_t ss0;

  uint32_t esp1;
  uint32_t ss1;

  uint32_t esp2;
  uint32_t ss2;

  uint32_t cr3;
  uint32_t eip;
  uint32_t eflags;

  uint32_t eax;
  uint32_t ecx;
  uint32_t edx;
  uint32_t ebx;
  uint32_t esp;
  uint32_t ebp;
  uint32_t esi;
  uint32_t edi;

  uint32_t es;
  uint32_t cs;
  uint32_t ss;
  uint32_t ds;
  uint32_t fs;
  uint32_t gs;

  uint32_t ldt;

  uint16_t trap;
  uint16_t iomap_base;
} __attribute__((packed));
void sched_init(void);
void sched_handle_nm(void);

/* Scheduler-aware allocations are owned by the calling thread and are freed
 * automatically when its process exits. */
void *sched_kmalloc(uint32_t size);
void *sched_kmalloc_aligned(uint32_t size, uint32_t align);
void sched_kfree(void *ptr);

/* Cooperative scheduling and process lifecycle helpers. */
void sched_yield(void);
void sched_process_exit(uint32_t pid);

/* Uniprocessor lock for serializing I/O and preventing task/IRQ re-entry. */
void sched_io_lock(void);
void sched_io_unlock(void);
#endif
