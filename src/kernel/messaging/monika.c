// monika.c
// -------------------------
//
// Mikupedia - The Unfree encyclopedia
//
// Monika (Messaging tool)
// (This refers to the messaging tool in the Almond operating system. For other
// uses, see: Monika_(Disambiguation))
//
// Article | Talk
//
// From Mikupedia - The Unfree encyclopedia
//
// +--------------------------------------------------------------------------+
// | This article is a **stub**. You can help Mikupedia by expanding it.      |
// |                                                                          |
// | See also: https://www.github.com/potato-master369/almond/issues          |
// | Report issues or suggest improvements on GitHub.                         |
// +--------------------------------------------------------------------------+
//
// About
//
// Monika, here, is not the character from popular series ドキドキ文芸部 (Rj:
// Doki-Doki Bungei-bu/EN: Doki Doki Literature Club), [1] rather an acronym
// for "MONItor Kernel Access". It serves as a service to monitor kernel
// messages, and rotates them as a queue. It is part of the Almond messaging
// subsystem and as such shares a header with it. [2]
//
// Features
//
// It supports log levels [2], denoted as MESSAGING_L_*. It may store a number
// of messages, decided at runtime through bootloader command line configuration
// or defined defaults.
//
// Location
//
// It may be found in the Almond source tree at `src/kernel/messaging/monika.c`.
//
// Sources:
//   1. D. Salvato - Doki Doki Literature Club (ddlc.moe); Accessed 30/11/2026
//   2. potato-master369 (Pseudonym) - Almond
//   (github.com/potato-master369/almond); Accessed 30/11/2026

#include "helpers/datasrct.h"
#include "kernel_types.h"
#include "messaging.h"
#include "mmu/kmalloc.h"
#include "helpers/string.h"
#include "tty/vt100.h"
#include "drv/com.h"
#include "user/sched.h"
#include "clock/clock.h"
#include "panic.h"

monika_features_t monika_features = {MESSAGING_L_DEBUG};
static monika_entry_t *monika_entries;
static size_t monika_count;
static size_t monika_size = 1024;
static size_t monika_head;

void monika_init(void) {
  monika_count = 0;
  monika_head = 0;
  monika_entries = kmalloc(sizeof(monika_entry_t) * monika_size);
  if (!monika_entries)
    panic_printa(0xd0cb, "MONIKA_KMALLOC_FAIL");
}

void monika_append_message(uint8_t loglevel, char *message) {
  size_t index;
  if (monika_count < monika_size) {
    index = (monika_head + monika_count) % monika_size;
    monika_count++;
  } else {
    index = monika_head;
    monika_head = (monika_head + 1) % monika_size;
  }

  monika_entries[index].timestamp = clock_get_ms_since_boot();
  monika_entries[index].loglevel = loglevel;
  strncpy(monika_entries[index].message, message, sizeof(monika_entries[index].message));
  monika_entries[index].message[sizeof(monika_entries[index].message) - 1] = '\0';
}

monika_entry_t *monika_get_message(size_t index) {
  if (index >= monika_size)
	  return NULL;
  return &monika_entries[(index + monika_head) % monika_size];
}

size_t monika_get_size(void) {
  return monika_size;
}

// Serialize the message ring and terminal output across scheduler tasks.
void ts_monika_send_message(uint8_t loglevel, char *message) {
  sched_io_lock();
  if (loglevel >= monika_features.defll) {
    sched_io_unlock();
    return;
  }
  monika_append_message(loglevel, message);
  if (loglevel == MESSAGING_L_WARN)
	  vt100_write_stream("\033[93m");
  if (loglevel == MESSAGING_L_ERROR)
	  vt100_write_stream("\033[91m");
  if (loglevel == MESSAGING_L_CRIT)
	  vt100_write_stream("\033]93m");
  if (loglevel == MESSAGING_L_ALERT)
	  vt100_write_stream("\033[93m");
  if (loglevel == MESSAGING_L_EMERGENCY)
	  vt100_write_stream("\033[97;101m");
  vt100_write_stream(message);
  for (int i = 0; message[i] != '\0'; ++i) {
    com_send_char(message[i]);
  }
  if (loglevel <= MESSAGING_L_WARN)
	  vt100_write_stream("\033[0m");
  sched_io_unlock();
}
