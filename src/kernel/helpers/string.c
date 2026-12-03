#include "kernel_types.h"

size_t strcspn(const char *s1, const char *s2) {
  const char *p;
  const char *scan;

  for (p = s1; *p != '\0'; ++p) {
    for (scan = s2; *scan != '\0'; ++scan) {
      if (*p == *scan) {
        return (size_t)(p - s1);
      }
    }
  }

  return (size_t)(p - s1);
}

char *strncpy(char *dest, const char *src, size_t n) {
  size_t i;

  for (i = 0; i < n && src[i] != '\0'; i++)
    dest[i] = src[i];
  for (; i < n; i++)
    dest[i] = '\0';

  return dest;
}

char *strchr(const char *s, int c) {
  char target = (char)c;
  do {
    if (*s == target) {
      return (char *)s;
    }
  } while (*s++);

  return NULL;
}
