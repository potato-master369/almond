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

#include "messaging.h"
#include "kernel_types.h"
#include "helpers/datasrct.h"
#include "mmu/kmalloc.h"
#include "panic.h"

monika_features_t monika_features;
kqlist_t *monika_message_q;

void monika_init(void) {
  int res;
  monika_message_q = datasrct_kqlist_init(monika_features.defll, kfree, &res);
  if (res != D_RSUCCESS) {
    panic_printa(0xd0cb, "MONIKA_KQLIST_FAIL");
    // NOTREACHED
  }
}
