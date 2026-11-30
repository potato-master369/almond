// cmdline.c
// ----------------------------
// Handler for cmdline of kernel
// kek
#include "disk/disk.h"
#include "disk/drv/ide.h"
#include "helpers/string.h"
#include "messaging/drv/com.h"
#include "messaging/messaging.h"

#include "cmdline.h"

extern disk_featuremask_t disk_drivermasks;
extern ide_featuremask_t ide_featuremask;
extern core_featuremask_t core_featuremask;
extern com_featureset_t com_featureset;
extern monika_features_t monika_features;
extern char rootdisk[64];
extern char rootfstype[64];
uint16_t checkmask;

void cmdline_parse_cmdline(const char *cmdline) {
  int p, s;
  char wordbuf[64]; // kmalloc not active yet?
  checkmask = 0;
  s = 0;
  while (cmdline[s] != '\0') {
    p = 0;
    while (cmdline[s] != ' ' && cmdline[s] != '\0' && p < 63) {
      wordbuf[p] = cmdline[s];
      ++p;
      ++s;
    }
    wordbuf[p] = '\0'; // null-terminate
    // parse
    message_send_message(MESSAGING_L_INFO, " cmdline: word \"");
    message_send_message(MESSAGING_L_INFO, wordbuf);
    message_send_message(MESSAGING_L_INFO, "\"\n");
    if (strncmp(wordbuf, "root=", 5) == 0) {
      strcpy(rootdisk, wordbuf + 5);
      checkmask |= (1U << 0);
    } else if (strncmp(wordbuf, "rootfs_type=", 12) == 0) {
      strcpy(rootfstype, wordbuf + 12);
      checkmask |= (1U << 1);
    } else if (strncmp(wordbuf, "-ide.dma", sizeof(wordbuf)) == 0) {
      ide_featuremask.dma = true;
    } else if (strncmp(wordbuf, "-ide", sizeof(wordbuf)) == 0) {
      disk_drivermasks.ide = true;
    } else if (strncmp(wordbuf, "-bsman", sizeof(wordbuf)) == 0) {
      core_featuremask.bsman = true;
    } else if (strncmp(wordbuf, "gvt", sizeof(wordbuf)) == 0) {
      core_featuremask.gvt = false;
      core_featuremask.bsman = true; // gvt implies -bsman
    } else if (strncmp(wordbuf, "com.com", 7) == 0 && wordbuf[7] != '\0') {
      switch (wordbuf[7]) {
      case '1':
        com_featureset.com1 = true;
        break;
      case '2':
        com_featureset.com2 = true;
        break;
      default:
        message_send_message(MESSAGING_L_WARN,
                             "WARN:cmdline: unknown com.com* setting\n");
        break;
      }
    } else if (strncmp(wordbuf, "-com.com", 8) == 0 && wordbuf[8] != '\0') {
      switch (wordbuf[7]) {
      case '1':
        com_featureset.com1 = false;
        break;
      case '2':
        com_featureset.com2 = false;
        break;
      default:
        message_send_message(MESSAGING_L_WARN,
                             "WARN:cmdline: unknown com.com* setting\n");
        break;
      }
    } else if (strncmp(wordbuf, "v=", 2) == 0 & wordbuf[2] != '\0') {
      if (wordbuf[2] >= '0' && wordbuf[2] <= '9')
        monika_features.defll = wordbuf[2] - '0';
      else
        message_send_message(MESSAGING_L_WARN,
                             "WARN:cmdline: unknown v setting\n");
    } else {
      char msgbuf[256] = "WARN:cmdline: unrecognised option: ";
      append_string(msgbuf, wordbuf, sizeof(msgbuf));
      append_string(msgbuf, "\n", sizeof(msgbuf));
      message_send_message(MESSAGING_L_INFO, msgbuf);
    }
    ++s;
  }
}
