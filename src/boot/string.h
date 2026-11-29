#ifndef STRING_H
#define STRING_H
#include "bl_types.h"
#define NULL (void*)0

#if defined(__GNUC__) || defined(__clang__)
typedef uint32_t __attribute__((__may_alias__)) u32_alias;
#else
typedef uint32_t u32_alias;
#endif
static inline int bl_strncmp(const char *s1, const char *s2, int n) {
  while (n-- && *s1 && (*s1 == *s2))
    s1++, s2++;
  return n == (int)-1 ? 0 : *(unsigned char *)s1 - *(unsigned char *)s2;
}
static inline char *itoa(int n, char *s) {
  char *p = (n < 0 ? (*s++ = '-'), s : s);
  return (n / 10 ? p = itoa(n / 10 > 0 ? n / 10 : -(n / 10), p) : p),
         *p++ = '0' + (n < 0 ? -(n % 10) : n % 10), *p = 0, p;
}
static inline void memcpy(void *dst, const void *src, uint32_t n) {
  for (uint32_t i = 0; i < n; ++i)
    ((uint8_t *)dst)[i] = ((uint8_t *)src)[i];
}

static inline int append_string(char *buf, char *to_append, uint32_t sizeof_buf) {
  if (!buf || !to_append || sizeof_buf == 0) {
    return -1;
  }

  uint32_t cur_len = 0;
  while (buf[cur_len] != '\0' && cur_len < sizeof_buf) {
    cur_len++;
  }
  if (cur_len >= sizeof_buf) {
    return -1; // buf already full / not null-terminated in range
  }

  uint32_t space_left = sizeof_buf - cur_len - 1; // reserve room for null
  uint32_t i = 0;

  while (to_append[i] != '\0' && i < space_left) {
    buf[cur_len + i] = to_append[i];
    i++;
  }

  buf[cur_len + i] = '\0';

  return (to_append[i] == '\0') ? 0 : -1;
}

static inline int append_uint(char *buf, uint32_t to_append, uint32_t sizeof_buf) {
  if (!buf || sizeof_buf == 0) {
    return -1;
  }

  char tmp[12];
  itoa(to_append, tmp);

  uint32_t cur_len = 0;
  while (buf[cur_len] != '\0' && cur_len < sizeof_buf) {
    cur_len++;
  }
  if (cur_len >= sizeof_buf) {
    return -1;
  }

  uint32_t space_left = sizeof_buf - cur_len - 1;
  uint32_t i = 0;

  while (tmp[i] != '\0' && i < space_left) {
    buf[cur_len + i] = tmp[i];
    i++;
  }

  buf[cur_len + i] = '\0';

  return (tmp[i] == '\0') ? 0 : -1;
}


static inline char *bl_strcpy(char *dest, const char *src) {
    if (dest == NULL || src == NULL) {
        return (char*)NULL;
    }

    char *saved_dest = dest;

    while ((*dest++ = *src++) != '\0') {
    }

    return saved_dest;
}

// needed by the ext2 driver i stole
static inline int memcmp(const void *s1, const void *s2, size_t n) {
    const unsigned char *p1 = (const unsigned char *)s1;
    const unsigned char *p2 = (const unsigned char *)s2;

    while (n > 0) {
        if (*p1 != *p2) {
            return *p1 - *p2;
        }
        p1++;
        p2++;
        n--;
    }

    return 0;
}

static inline void *memset(void *dest, int c, size_t n) {
    unsigned char *s = (unsigned char *)dest;
    unsigned char val = (unsigned char)c;

    // 1. Fill head and tail with minimal branching
    if (!n) return dest;
    s[0] = s[n - 1] = val;
    if (n <= 2) return dest;
    s[1] = s[n - 2] = val;
    s[2] = s[n - 3] = val;
    if (n <= 6) return dest;
    s[3] = s[n - 4] = val;
    if (n <= 8) return dest;

    // 2. Align pointer to a 4-byte boundary
    size_t k = -(uint32_t)s & 3;
    s += k;
    n -= k;
    n &= ~(size_t)3;

    // 3. Broadcast byte to 32-bit word and unroll 32 bytes per loop
    uint32_t c32 = ((uint32_t)-1 / 255) * val;

    for (; n >= 32; n -= 32, s += 32) {
        *(u32_alias *)(s + 0)  = c32;
        *(u32_alias *)(s + 4)  = c32;
        *(u32_alias *)(s + 8)  = c32;
        *(u32_alias *)(s + 12) = c32;
        *(u32_alias *)(s + 16) = c32;
        *(u32_alias *)(s + 20) = c32;
        *(u32_alias *)(s + 24) = c32;
        *(u32_alias *)(s + 28) = c32;
    }

    // 4. Clean up remaining 4-byte words
    for (; n; n -= 4, s += 4) {
        *(u32_alias *)s = c32;
    }

    return dest;
}

#endif // BOOT_STRING_H

