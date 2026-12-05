// sched.c
// --------------------------------
// Scheduling idk
//
// Stolen from: https://wiki.osdev.org/Brendan%27s_Multi-tasking_Tutorial
#include "sched.h"
#include "clock/drv/pit.h"
#include "helpers/string.h"
#include "kernel_types.h"
#include "messaging/messaging.h"
#include "mmu/kmalloc.h"

// macros
#define KERNEL_STACK_SIZE (64 * 1024)

typedef void (*kernel_task_entry_t)(void);
struct tss_entry kernel_tss;

extern __attribute__((noreturn)) void task_exit_halt(void);
struct thread_control_block *current_task_TCB;
static struct thread_control_block *fpu_owner;
static bool_t fpu_fxsave_supported;

typedef struct sched_allocation {
  struct thread_control_block *owner;
  void *pointer;
  bool_t aligned;
  struct sched_allocation *next;
} sched_allocation_t;

static sched_allocation_t *sched_allocations;
static volatile uint32_t sched_io_lock_word;
static uint32_t sched_io_lock_flags;

extern void switch_to_task(struct thread_control_block *next_thread);
extern void start_first_task(struct thread_control_block *c);
extern void gdt_set_tss(uint32_t base, uint32_t limit);
extern void tss_load(uint16_t selector);
struct thread_control_block *create_new_task(uint32_t pid,
                                             kernel_task_entry_t startingEIP);

// Helpers
static inline uint32_t read_cr3(void) {
  uint32_t value;
  __asm__ volatile("mov %%cr3, %0" : "=r"(value));
  return value;
}

/* The current kernel is uniprocessor: masking IRQs makes scheduler metadata
 * updates atomic with respect to both the PIT preemption and other tasks. */
static inline uint32_t sched_irq_save(void) {
  uint32_t flags;
  __asm__ volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");
  return flags;
}

static inline void sched_irq_restore(uint32_t flags) {
  __asm__ volatile("pushl %0; popfl" : : "rm"(flags) : "memory", "cc");
}

static bool_t sched_track_allocation(struct thread_control_block *owner,
                                     void *pointer, bool_t aligned) {
  sched_allocation_t *allocation;
  if (!pointer)
    return FALSE;

  allocation = (sched_allocation_t *)kmalloc(sizeof(*allocation));
  if (!allocation) {
    if (aligned)
      kfree_aligned(pointer);
    else
      kfree(pointer);
    return FALSE;
  }
  allocation->owner = owner;
  allocation->pointer = pointer;
  allocation->aligned = aligned;
  allocation->next = sched_allocations;
  sched_allocations = allocation;
  return TRUE;
}

static void *sched_allocate(uint32_t size, uint32_t align, bool_t aligned) {
  uint32_t flags = sched_irq_save();
  struct thread_control_block *owner = current_task_TCB;
  void *pointer;

  if (aligned)
    pointer = kmalloc_aligned(size, align);
  else
    pointer = kmalloc(size);
  if (pointer && !sched_track_allocation(owner, pointer, aligned))
    pointer = NULL;

  sched_irq_restore(flags);
  return pointer;
}

void *sched_kmalloc(uint32_t size) {
  return sched_allocate(size, 0, FALSE);
}

void *sched_kmalloc_aligned(uint32_t size, uint32_t align) {
  if (align > 1 && (align & (align - 1)) != 0)
    return NULL;
  if (align > 1 && size > UINT32_MAX - align - sizeof(void *))
    return NULL;
  return sched_allocate(size, align, TRUE);
}

static bool_t sched_untrack_and_free(void *pointer) {
  sched_allocation_t **link = &sched_allocations;
  while (*link) {
    sched_allocation_t *allocation = *link;
    if (allocation->pointer == pointer) {
      *link = allocation->next;
      if (allocation->aligned)
        kfree_aligned(allocation->pointer);
      else
        kfree(allocation->pointer);
      kfree(allocation);
      return TRUE;
    }
    link = &allocation->next;
  }
  return FALSE;
}

void sched_kfree(void *pointer) {
  uint32_t flags;
  if (!pointer)
    return;
  flags = sched_irq_save();
  if (!sched_untrack_and_free(pointer))
    kfree(pointer);
  sched_irq_restore(flags);
}

static void sched_reap_task_allocations(struct thread_control_block *owner) {
  sched_allocation_t **link = &sched_allocations;
  while (*link) {
    sched_allocation_t *allocation = *link;
    if (allocation->owner == owner) {
      *link = allocation->next;
      if (allocation->aligned)
        kfree_aligned(allocation->pointer);
      else
        kfree(allocation->pointer);
      kfree(allocation);
    } else {
      link = &allocation->next;
    }
  }
}

static void sched_fpu_init(void) {
  uint32_t eax = 1;
  uint32_t ebx, ecx, edx;
  uint32_t cr0;
  uint32_t cr4;

  __asm__ volatile("cpuid"
                   : "+a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx));
  (void)ebx;
  (void)ecx;
  fpu_fxsave_supported = (edx & (1u << 24)) != 0;

  __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
  cr0 |= 1u << 1;  // MP: enable FWAIT to report pending FPU exceptions.
  cr0 &= ~(1u << 2); // EM: allow FPU instructions to execute.
  cr0 &= ~(1u << 3); // Clear TS while configuring the FPU.
  __asm__ volatile("mov %0, %%cr0" : : "r"(cr0) : "memory");

  if (fpu_fxsave_supported) {
    __asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= 1u << 9; // OSFXSR: enable FXSAVE/FXRSTOR and SSE state.
    if (edx & (1u << 25))
      cr4 |= 1u << 10; // OSXMMEXCPT: enable unmasked SIMD exceptions.
    __asm__ volatile("mov %0, %%cr4" : : "r"(cr4) : "memory");
  }

  __asm__ volatile("fninit");
  cr0 |= 1u << 3; // Lazy FPU switching: trap on first use by each task.
  __asm__ volatile("mov %0, %%cr0" : : "r"(cr0) : "memory");
}

static void fpu_save(uint8_t *state) {
  if (fpu_fxsave_supported)
    __asm__ volatile("fxsave (%0)" : : "r"(state) : "memory");
  else
    __asm__ volatile("fnsave (%0)" : : "r"(state) : "memory");
}

static void fpu_restore(const uint8_t *state) {
  if (fpu_fxsave_supported)
    __asm__ volatile("fxrstor (%0)" : : "r"(state) : "memory");
  else
    __asm__ volatile("frstor (%0)" : : "r"(state) : "memory");
}

static void fpu_initialize_task(struct thread_control_block *task) {
  __asm__ volatile("fninit");
  if (fpu_fxsave_supported) {
    const uint32_t default_mxcsr = 0x1f80;
    __asm__ volatile("ldmxcsr %0" : : "m"(default_mxcsr));
  }
  fpu_save(task->fpu_state);
  task->has_used_fpu = TRUE;
}

static void sched_reap_exited_tasks(struct thread_control_block *current) {
  struct thread_control_block *previous;
  struct thread_control_block *candidate;

  if (!current || !current->next)
    return;

  /* Keep the active task as the ring anchor. In particular, never free its
   * kernel stack here; a task's own stack is reclaimed after a later switch. */
  previous = current;
  candidate = current->next;
  while (candidate != current) {
    if (candidate->state == A_SCHED_STATE_STOPED) {
      previous->next = candidate->next;
      if (fpu_owner == candidate)
        fpu_owner = NULL;
      sched_reap_task_allocations(candidate);
      if (candidate->stack_base)
        kfree(candidate->stack_base);
      kfree_aligned(candidate);
      candidate = previous->next;
      continue;
    }
    previous = candidate;
    candidate = candidate->next;
    if (!candidate)
      break;
  }
}

void sched_process_exit(uint32_t pid) {
  uint32_t flags = sched_irq_save();
  struct thread_control_block *first = current_task_TCB;
  struct thread_control_block *task = first;
  bool_t exiting_current = FALSE;

  if (task) {
    do {
      if (task->pid == pid) {
        task->state = A_SCHED_STATE_STOPED;
        if (task == first)
          exiting_current = TRUE;
      }
      task = task->next;
    } while (task && task != first);
  }
  sched_irq_restore(flags);

  if (exiting_current)
    sched_yield();
}

static void task_exit(void) {
  if (current_task_TCB)
    sched_process_exit(current_task_TCB->pid);
  task_exit_halt();
}

// Replace with actual code to halt task
//  - Should stop task, remove from pool, and switch to another task without returning
__attribute__((noreturn)) void task_exit_halt(void) {
  __asm__ volatile("cli\n"
               "1:\n"
               "hlt\n"
               "jmp 1b\n"); // spin

  __builtin_unreachable();
}

// Dummy tasks used for testing
void dummy_task(void) {
  for (;;) {
    ts_monika_send_message(MESSAGING_L_INFO, " dummy task 1\n");
  }
}
void dummy_task2(void) {
  for (;;) {
    ts_monika_send_message(MESSAGING_L_INFO, " dummy task 2\n");
  }
}


void tss_init(void) {
  memset(&kernel_tss, 0, sizeof(kernel_tss));

  kernel_tss.ss0 = 0x10; // kernel data selector
  kernel_tss.esp0 = (uint32_t)0xC9F00000;

  kernel_tss.iomap_base = sizeof(struct tss_entry);

  gdt_set_tss((uint32_t)&kernel_tss, sizeof(struct tss_entry) - 1);

  tss_load(0x18);
}

bool_t sched_schedule(void) {
  struct thread_control_block *current = current_task_TCB;
  struct thread_control_block *candidate;

  if (!current || !current->next)
    return TRUE;

  sched_reap_exited_tasks(current);

  // Walk the circular task list once, selecting only runnable tasks.
  candidate = current->next;
  while (candidate != current) {
    if (candidate->state == A_SCHED_STATE_RUNNING) {
      // The assembly switch saves the outgoing ESP before changing the current
      // task pointer, so leave that part of the context switch there.
      switch_to_task(candidate);
      return TRUE;
    }
    candidate = candidate->next;
    if (!candidate)
      break;
  }

  if (current->state == A_SCHED_STATE_RUNNING)
    return TRUE;

  // There is no runnable task left. Do not return into an exited task.
  task_exit_halt();
  return TRUE;
}

void sched_yield(void) {
  uint32_t flags = sched_irq_save();
  if (current_task_TCB && current_task_TCB->next)
    sched_schedule();
  sched_irq_restore(flags);
}

void sched_io_lock(void) {
  for (;;) {
    uint32_t flags = sched_irq_save();
    uint32_t value = 1;

    __asm__ volatile("xchgl %0, %1"
                     : "+r"(value), "+m"(sched_io_lock_word)
                     :
                     : "memory");
    if (value == 0) {
      /* On this uniprocessor, keep interrupts masked for the whole critical
       * section so neither a task switch nor an interrupt can re-enter I/O. */
      sched_io_lock_flags = flags;
      return;
    }

    sched_irq_restore(flags);
    sched_yield();
  }
}

void sched_io_unlock(void) {
  uint32_t flags = sched_io_lock_flags;
  __asm__ volatile("" : : : "memory");
  sched_io_lock_word = 0;
  sched_irq_restore(flags);
}

void sched_handle_nm(void) {
  struct thread_control_block *current = current_task_TCB;
  uint32_t cr0;

  // #NM is raised because CR0.TS was set on a task switch. Clear it before
  // using any FPU save/restore instruction in this handler.
  __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
  cr0 &= ~(1u << 3);
  __asm__ volatile("mov %0, %%cr0" : : "r"(cr0) : "memory");

  if (!current || fpu_owner == current)
    return;

  if (fpu_owner && fpu_owner->has_used_fpu)
    fpu_save(fpu_owner->fpu_state);

  if (current->has_used_fpu)
    fpu_restore(current->fpu_state);
  else
    fpu_initialize_task(current);

  fpu_owner = current;
}

void sched_init(void) {
  struct thread_control_block *first;
  struct thread_control_block *second;

  tss_init();
  sched_fpu_init();
  first = create_new_task(0, dummy_task);
  second = create_new_task(1, dummy_task2);
  if (!first || !second) {
    message_send_message(MESSAGING_L_ERROR, "ERR:sched: failed to create test tasks\n");
    for (;;)
      __asm__ volatile("hlt");
  }

  first->next = second;
  second->next = first;
  current_task_TCB = first;

  pit_set_scheduler_callback(sched_schedule);
  start_first_task(first); // preemptive scheduling starts on PIT ticks
  message_send_message(MESSAGING_L_INFO, " sched: init returned unexpectedly\n");
}

void task_startup(kernel_task_entry_t entry) {
  // A freshly created task can be selected from inside the PIT interrupt.
  // It starts on a clean stack rather than returning through that task's iret.
  __asm__ volatile("sti" ::: "memory");
  entry();
  task_exit();
}

struct thread_control_block *create_new_task(uint32_t pid,
                                             kernel_task_entry_t startingEIP) {
  struct thread_control_block *f;

  f = kmalloc_aligned(sizeof(struct thread_control_block), 16);
  if (!f)
    return NULL;
  memset(f, 0, sizeof(*f));

  void *stack_base = kmalloc(KERNEL_STACK_SIZE);
  if (!stack_base) {
    kfree_aligned(f);
    return NULL;
  }
  f->stack_base = stack_base;

  uintptr_t stack_top = (uintptr_t)stack_base + KERNEL_STACK_SIZE;

  stack_top &= ~(uintptr_t)0xF;

  uint32_t *stack = (uint32_t *)stack_top;

  // Construct initial cdecl stack.
  *--stack = (uint32_t)startingEIP;    // Argument
  *--stack = (uint32_t)task_exit_halt; // Fake return address
  *--stack = (uint32_t)task_startup;   // Initial EIP

  // Initial register values.
  *--stack = 0; // EBX
  *--stack = 0; // ESI
  *--stack = 0; // EDI
  *--stack = 0; // EBP

  f->pid = pid;
  f->state = A_SCHED_STATE_RUNNING;
  f->esp = stack;
  f->esp0 = (void *)stack_top;
  f->next = NULL;

  // TODO: Fix this when we move from flat addressing
  uint32_t cr3 = read_cr3();

  f->cr3 = (void *)cr3;
  f->time_used = 0;

  return f;
}
