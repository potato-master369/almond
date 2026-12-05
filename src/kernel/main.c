// kernel main.c
// --------------------------
#include "handoff_struct.h"
#include "clock/rng.h"
#include "cmdline.h"
#include "disk/disk.h"
#include "disk/part/part.h"
#include "helpers/rootdisk.h"
#include "framebuffer/bsman.h"
#include "framebuffer/fb.h"
#include "helpers/string.h"
#include "idt/idt.h"
#include "messaging/messaging.h"
#include "messaging/drv/gvt.h"
#include "mmu/e820.h"
#include "mmu/kmalloc.h"
#include "mmu/pmm.h"
#include "mmu/vmm.h"
#include "panic.h"
#include "pci/pci.h"
#include "clock/clock.h"
#include "cpu/cpu.h"
#include "input/input.h"
#include "input/keymaps/keymap.h"
#include "tty/vt100.h"
#include "user/sched.h"
#include "defines.h"

extern fb_surface_t fb0;
#ifndef ALMOND_NO_SPLASH
extern const uint32_t bootsplash_img[];
#endif
int64_t boottime;
extern uint16_t checkmask;
extern almond_ktime_t ctime;

core_featuremask_t core_featuremask = {
	.bsman = false,
	.gvt = true
};

char rootdisk[64];
char rootfstype[64];
extern void gdt_install(void);
/* // uncomment to test the BSOD!
static void intentional_panic(void) {
  // divide by zero to trigger a panic
  int a = 0;
  __asm__ volatile("movl $1, %%eax\n\t"
                   "divl %0"
                   :
                   : "r"(a)
                   : "eax", "edx");
}
*/

almond_handoff_t handoff_kerncopy;
void kmain(almond_handoff_t *f) {
  int res;
  gdt_install();
  if (f->magic[0] != 'a' || f->magic[1] != 'l' || f->magic[2] != 'm' ||
      f->magic[3] != 'o' || f->magic[4] != 'n' || f->magic[5] != 'd') {
    message_send_message(MESSAGING_L_INFO, " kmain: invalid magic\n");
    panic_printa(0xD001, "INVALID_MAGIC");
  }
  handoff_kerncopy = *f;
  cmdline_parse_cmdline(handoff_kerncopy.cmdline);
  message_init();
  idt_init();
  message_send_message(MESSAGING_L_INFO, " kmain: cmdline: ");
  message_send_message(MESSAGING_L_INFO, handoff_kerncopy.cmdline);
  message_send_message(MESSAGING_L_INFO, "\n");
  char buf[64];
  itoa((int)(handoff_kerncopy.mmap_ptr), buf);
  message_send_message(MESSAGING_L_INFO, " kmain: mmap pointer at ");
  message_send_message(MESSAGING_L_INFO, buf);
  message_send_message(MESSAGING_L_INFO, "\n");
  message_send_message(MESSAGING_L_INFO, buf);
  pmm_process_e820(handoff_kerncopy.mmap_ptr, handoff_kerncopy.mmap_count);
  vmm_init();
  kmalloc_init();
  if (fb_init() != 0) {
    vmm_map_phys_to_virt(vmm_current_pagemap(), 0x000B8000u, 0x000B8000u);
    panic_vga_panic();
  }
  if (checkmask != 3) {
    panic_printa(0xd07b, "ROOT_M_FAIL");
  }
  if (!core_featuremask.gvt) {
    gvt_init();
    goto dontdrawgboot;
  }
  for (uint32_t x = 0; x < fb0.width; ++x) {
    for (uint32_t y = 0; y < fb0.height; ++y) {
      fb0.write_pixel(x, y, 0x4a4a9900, &fb0);
    }
  }
#ifndef ALMOND_NO_SPLASH
  for (int y = 0; y < 480; ++y) {
    for (int x = 0; x < 640; ++x) {
      fb0.write_pixel((fb0.width / 2 - 320) + x, (fb0.height / 2 - 240) + y,
                      bootsplash_img[y * 640 + x], &fb0);
    }
  }
#endif
  for (uint32_t y = fb0.height - 16; y < fb0.height; ++y) {
    for (uint32_t x = 0; x < fb0.width; ++x) {
      fb0.write_pixel(x, y, 0xffffffff, &fb0);
    }
  }
  fb0.update_fb(&fb0);
dontdrawgboot:
  if (!core_featuremask.bsman)
    bsman_init();
  boottime = clock_init();
  message_send_message(MESSAGING_L_INFO, " kmain: quack!\n");
  cpu_init();
  rng_seed(ctime); // seed on current time
  pci_init();
  disk_init();
  message_send_message(MESSAGING_L_INFO, " kmain: will now attempt to mount rootfs.\n");
  char prettyname[32];
  uint32_t partition;
  if (!rootdisk_parse(rootdisk, prettyname, sizeof(prettyname), &partition)) {
    message_send_message(MESSAGING_L_ERROR, "ERR:kmain: invalid param for root device!\n");
    panic_printa(0xD07B, "ROOT_M_FAIL");
  }

  // mount le part
  uint8_t root_d_i = disk_get_by_prettyname(prettyname);
  if (root_d_i == 255) {
    message_send_message(MESSAGING_L_ERROR, "ERR:kmain: no such disk by prettyname!\n");
    panic_printa(0xD07B, "ROOT_M_FAIL");
  }
  disk_info_t *root_d_p = disk_get_disk(root_d_i);
  res = part_mount_drive(root_d_p, partition, 'c', rootfstype);
  switch (res) {
    case -1:
	    message_send_message(MESSAGING_L_ERROR, "ERR:kmain: root partition not available!\n");
	    panic_printa(0xD07B, "ROOT_M_FAIL");
	    // NOTREACHED
	    break; // make gcc stfu
    case -2:
	    message_send_message(MESSAGING_L_ERROR, "ERR:kmain: failed to mount root partition!\n");
	    panic_printa(0xD07B, "ROOT_M_FAIL");
	    // NOTREACHED
	    break; // make gcc stfu
    case 0:
	    message_send_message(MESSAGING_L_INFO, " kmain: mounted root successfully!\n");
	    break;
  }

  // input setup
  input_init();
  keymap_init();
  char message[256] = " kmain: ms since boot: ";
  append_uint(message, clock_get_ms_since_boot(), sizeof(message));
  append_string(message, "\n", sizeof(message));
  message_send_message(MESSAGING_L_INFO, message);

  gvt_disable();
  bsman_exit();
  vt100_init();
  vt100_write_stream("Almond VT100-compatible driver\n");
  monika_init();
  sched_init();
  for (;;)
    ;
}
