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

char *strchr(const char *s, int c) {
  char target = (char)c;
  do {
    if (*s == target) {
      return (char *)s;
    }
  } while (*s++);

  return NULL;
}

void *memmove(void *dest, const void *src, size_t n) {
  unsigned char *d = (unsigned char *)dest;
  const unsigned char *s = (const unsigned char *)src;

  if (d == s || n == 0) {
    return dest;
  }

  if (d < s) {
    while (n--) {
      *d++ = *s++;
    }
  } else {
    d += n;
    s += n;
    while (n--) {
      *--d = *--s;
    }
  }

  return dest;
}
