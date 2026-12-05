#ifndef MESSAGING_H
#define MESSAGING_H
#include "kernel_types.h"
#include "clock/clock.h"
void message_init(void);
void message_send_message(uint8_t loglevel, const char *message);
#define MESSAGING_L_EMERGENCY 0
#define MESSAGING_L_ALERT     1
#define MESSAGING_L_CRIT      2
#define MESSAGING_L_ERROR     3
#define MESSAGING_L_WARN      4
#define MESSAGING_L_NOTICE    5
#define MESSAGING_L_INFO      6
#define MESSAGING_L_DEBUG     7
// monika subsys info
typedef struct {
  uint8_t loglevel;
  almond_ktime_t timestamp;
  char message[128];
} monika_entry_t;
typedef struct {
  uint8_t defll;
} monika_features_t;
void ts_monika_send_message(uint8_t loglevel, char *message);
void monika_init(void);
#endif
