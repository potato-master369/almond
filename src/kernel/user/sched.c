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

extern void task_exit_halt(void);
struct thread_control_block *current_task_TCB;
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

static void task_exit(void) {}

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
    message_send_message(MESSAGING_L_INFO, " dummy task 1\n");
  }
}
void dummy_task2(void) {
  for (;;) {
    message_send_message(MESSAGING_L_INFO, " dummy task 2\n");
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
  struct thread_control_block *next;

  if (!current_task_TCB || !current_task_TCB->next ||
      current_task_TCB->next == current_task_TCB) {
    return true;
  }

  // switch_to_task saves the stack into current_task_TCB before updating it.
  // Leave the outgoing task selected until the assembly has saved its context.
  next = current_task_TCB->next;
  switch_to_task(next);
  return true;
}

void sched_init(void) {
  struct thread_control_block *first;
  struct thread_control_block *second;

  tss_init();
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

  f = kmalloc(sizeof(struct thread_control_block));
  if (!f)
    return NULL;

  void *stack_base = kmalloc(KERNEL_STACK_SIZE);
  if (!stack_base) {
    kfree(f);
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
  f->state = 0;
  f->esp = stack;
  f->esp0 = (void *)stack_top;
  f->next = NULL;

  // TODO: Fix this when we move from flat addressing
  uint32_t cr3 = read_cr3();

  f->cr3 = (void *)cr3;
  f->time_used = 0;

  return f;
}
