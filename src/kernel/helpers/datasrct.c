// datasrct.c
// ----------------------------
// Handling of kernel common
// primitives like vectors n shit

#include "kernel_types.h"
#include "mmu/kmalloc.h"

#include "datasrct.h"

#define DSET_RES(a)                                                            \
  do {                                                                         \
    if (res)                                                                   \
      *res = a;                                                                \
  } while (0);

#define DCHECK_ALLOCSIZE(a, ...)                                               \
  do {                                                                         \
    if (a >= (SIZE_MAX / sizeof(void *)) - 1) {                                \
      DSET_RES(D_EOPERATION);                                                  \
      return __VA_ARGS__;                                                      \
    }                                                                          \
  } while (0);
kvector_t *datasrct_kvector_new(size_t icap, int *res) {
  kvector_t *ret = kmalloc(sizeof(kvector_t));
  if (!ret) {
    DSET_RES(D_EKMALLOC_FAIL);
    return NULL;
  }
  ret->capacity = icap;
  ret->size = 0;
  ret->data = kmalloc(sizeof(void *) * icap);
  if (!ret->data) {
    kfree(ret);
    DSET_RES(D_EKMALLOC_FAIL);
    return NULL;
  }
  DSET_RES(D_RSUCCESS);
  return ret;
}

void datasrct_kvector_destroy(kvector_t *to) {
  if (!to)
    return;
  if (to->data)
    kfree(to->data);
  kfree(to);
}

void datasrct_kvector_push_back(kvector_t *to, void *item, int *res) {
  if (to->size == SIZE_MAX) {
    DSET_RES(D_EOPERATION);
    return;
  }
  DCHECK_ALLOCSIZE(to->size)
  if (to->size == to->capacity) {
    void **tmp = krealloc(to->data, sizeof(void *) * (to->size + 1));
    if (!tmp) {
      DSET_RES(D_EKMALLOC_FAIL);
      return;
    }
    to->data = tmp;
    to->capacity = to->size + 1;
  }
  to->data[to->size] = item;
  ++to->size;
  DSET_RES(D_RSUCCESS);
}

void datasrct_kvector_pop_back(kvector_t *to, int *res) {
  if (to->size == 0) {
    DSET_RES(D_EOPERATION);
    return;
  }
  --to->size;
  DSET_RES(D_RSUCCESS);
}

// Function to clamp capacity to size
void datasrct_kvector_clamp_cap(kvector_t *to, int *res) {
  void **tmp = krealloc(to->data, sizeof(void *) * (to->size));
  if (!tmp) {
    DSET_RES(D_EKMALLOC_FAIL);
    return;
  }
  to->data = tmp;
  to->capacity = to->size;
  DSET_RES(D_RSUCCESS);
}

void datasrct_kvector_clear(kvector_t *to, int *res) {
  to->size = 0;
  DSET_RES(D_RSUCCESS);
}

void *datasrct_kvector_get(kvector_t *to, size_t index, int *res) {
  if (index > to->size) { // bounds check
    DSET_RES(D_EOPERATION);
    return NULL;
  }
  DSET_RES(D_RSUCCESS);
  return to->data[index];
}

void datasrct_kvector_set(kvector_t *to, size_t index, void *value, int *res) {
  if (index > to->size) {
    DSET_RES(D_EOPERATION);
    return;
  }
  to->data[index] = value;
  DSET_RES(D_RSUCCESS);
}

void datasrct_kvector_reserve(kvector_t *to, size_t capacity, int *res) {
  if (to->capacity == capacity) {
    DSET_RES(D_RSUCCESS);
    return;
  }
  void **tmp = krealloc(to->data, sizeof(void *) * capacity);
  if (!tmp) {
    DSET_RES(D_EKMALLOC_FAIL);
    return;
  }
  to->data = tmp;
  DSET_RES(D_RSUCCESS);
  return;
}

void datasrct_kvector_insert(kvector_t *to, size_t index, void *item,
                             int *res) {
  if (index > to->size) {
    DSET_RES(D_EOPERATION);
    return;
  }
  if (index == to->size) {
    datasrct_kvector_push_back(to, item, res);
    return;
  }
  if (to->size == SIZE_MAX) {
    DSET_RES(D_EOPERATION);
    return;
  }
  if (to->size == to->capacity) {
    void **tmp = krealloc(to->data, sizeof(void *) * (to->size + 1));
    if (!tmp) {
      DSET_RES(D_EKMALLOC_FAIL);
      return;
    }
    to->data = tmp;
    to->capacity = to->size + 1;
  }
  to->data[to->size] = to->data[index];
  to->data[index] = item;
  ++to->size;
  DSET_RES(D_RSUCCESS);
}

void datasrct_kvector_insert_ordered(kvector_t *to, size_t index, void *item,
                                     int *res) {
  if (index > to->size) {
    DSET_RES(D_EOPERATION);
    return;
  }
  if (index == to->size) {
    datasrct_kvector_push_back(to, item, res);
    return;
  }
  if (to->size == SIZE_MAX) {
    DSET_RES(D_EOPERATION);
    return;
  }
  if (to->size == to->capacity) {
    void **tmp = krealloc(to->data, sizeof(void *) * (to->size + 1));
    if (!tmp) {
      DSET_RES(D_EKMALLOC_FAIL);
      return;
    }
    to->data = tmp;
    to->capacity = to->size + 1;
  }
  for (size_t i = to->size; i-- > index;) {
    to->data[i + 1] = to->data[i];
  }
  to->data[index] = item;
  ++to->size;
  DSET_RES(D_RSUCCESS);
}

void datasrct_kvector_remove(kvector_t *to, size_t index, int *res) {
  if (index >= to->size) {
    DSET_RES(D_EOPERATION);
    return;
  }
  to->data[index] = to->data[to->size - 1];
  --to->size;
  DSET_RES(D_RSUCCESS);
}

void datasrct_kvector_remove_ordered(kvector_t *to, size_t index, int *res) {
  if (index >= to->size) {
    DSET_RES(D_EOPERATION);
    return;
  }
  for (size_t i = index; i < to->size; ++i) {
    to->data[i] = to->data[i + 1];
  }
  --to->size;
  DSET_RES(D_RSUCCESS);
}

kqlist_t *datasrct_kqlist_init(size_t size, void ( *free_callback)(void *), int *res) {
  kqlist_t *ret;
  DCHECK_ALLOCSIZE(size, NULL);
  ret = kmalloc(sizeof(kqlist_t));
  if (!ret)
    goto kqlist_init_kmalloc_fail;
  ret->data = kmalloc(sizeof(void *) * size);
  if (!ret->data)
    goto kqlist_init_kmalloc_fail;
  ret->size = size;
  ret->head_i = 0;
  ret->free_callback = free_callback; // would typically just be kfree
  ret->count = 0;
  DSET_RES(D_RSUCCESS);
  return ret;
kqlist_init_kmalloc_fail:
  DSET_RES(D_EKMALLOC_FAIL);
  return NULL;
}

void *datasrct_kqlist_get(kqlist_t *to, size_t index, int *res) {
  if (index >= to->size) {
    DSET_RES(D_EOPERATION);
    return NULL;
  }
  DSET_RES(D_RSUCCESS);
  return to->data[(index + to->head_i) % to->size];
}

void datasrct_kqlist_push(kqlist_t *to, void *item, int *res) {
  size_t index;

  if (to->count < to->size) {
    index = (to->head_i + to->count) % to->size;
    to->count++;
  } else {
    index = to->head_i;

    to->free_callback(to->data[index]);
    to->head_i = (to->head_i + 1) % to->size;
  }

  to->data[index] = item;
  DSET_RES(D_RSUCCESS);
}

#undef DCHECK_ALLOCSIZE
#undef DSET_RES
