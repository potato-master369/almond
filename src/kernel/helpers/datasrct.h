#ifndef HELPERS_DATASRCT_H
#define HELPERS_DATASRCT_H
#include "kernel_types.h"

typedef struct _kvector {
  void **data;
  size_t size;
  size_t capacity;
} kvector_t;

// Results
#define D_RSUCCESS 0
#define D_EKMALLOC_FAIL 1
#define D_EOPERATION 2

// Functions

/**
 * @brief Creates a new kernel vector.
 *
 * @param icap Initial capacity of the vector.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 * @return Pointer to the newly created vector, or NULL on failure.
 */
kvector_t *datasrct_kvector_new(size_t icap, int *res);

/**
 * @brief Destroys a kernel vector and releases its allocated resources.
 *
 * @param to Pointer to the vector to destroy.
 */
void datasrct_kvector_destroy(kvector_t *to);

/**
 * @brief Appends an item to the end of a vector.
 *
 * @param to Pointer to the target vector.
 * @param item Pointer to the item to append.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_push_back(kvector_t *to, void *item, int *res);

/**
 * @brief Removes the last item from a vector.
 *
 * @param to Pointer to the target vector.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_pop_back(kvector_t *to, int *res);

/**
 * @brief Clamps the vector's capacity to the vector size.
 *
 * The vector's capacity is adjusted to match the size of the vector.
 *
 * @param to Pointer to the target vector.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_clamp_cap(kvector_t *to, int *res);

/**
 * @brief Removes all items from a vector without destroying the vector itself.
 *
 * @param to Pointer to the target vector.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_clear(kvector_t *to, int *res);

/**
 * @brief Retrieves an item at the specified index.
 *
 * @param to Pointer to the target vector.
 * @param index Zero-based index of the item to retrieve.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 * @return Pointer to the retrieved item, or NULL on failure.
 */
void *datasrct_kvector_get(kvector_t *to, size_t index, int *res);

/**
 * @brief Replaces the item at the specified index.
 *
 * @param to Pointer to the target vector.
 * @param index Zero-based index of the item to replace.
 * @param value Pointer to the replacement item.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_set(kvector_t *to, size_t index, void *value, int *res);

/**
 * @brief Ensures that the vector has at least the specified capacity.
 *
 * Does not reduce the vector's capacity if it already exceeds the requested
 * capacity.
 *
 * @param to Pointer to the target vector.
 * @param capacity Minimum required capacity.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_reserve(kvector_t *to, size_t capacity, int *res);

/**
 * @brief Inserts an item at the specified index in O(1) time.
 *
 * The item currently occupying the specified index is moved to the end
 * of the vector to make room for the new item. This operation does not
 * preserve the original ordering of elements.
 *
 * @param to Pointer to the target vector.
 * @param index Zero-based insertion index.
 * @param item Pointer to the item to insert.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_insert(kvector_t *to, size_t index, void *item, int *res);

/**
 * @brief Inserts an item at the specified index while preserving element order.
 *
 * Existing elements at and after the insertion index are shifted right.
 *
 * @param to Pointer to the target vector.
 * @param index Zero-based insertion index.
 * @param item Pointer to the item to insert.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_insert_ordered(kvector_t *to, size_t index, void *item,
                                     int *res);

/**
 * @brief Inserts an item at the specified index in O(1) time.
 *
 * The item currently at the end is moved to the specified index and the size
 * of the vector is reduced by one. This does not preserve the order of elements
 * in the vector.
 *
 * @param to Pointer to the target vector.
 * @param index Zero-based removal index.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_remove(kvector_t *to, size_t index, int *res);

/**
 * @brief Inserts an item at the specified index while preserving element order.
 *
 * Existing elements after the insertion index are shifted left.
 *
 * @param to Pointer to the target vector.
 * @param index Zero-based removal index.
 * @param res Optional pointer to receive the operation result.
 *            May be NULL.
 */
void datasrct_kvector_remove_ordered(kvector_t *to, size_t index, int *res);

typedef struct {
  void **data;
  size_t size;
  size_t count;
  void (*free_callback)(void *);
  size_t head_i;
} kqlist_t;

/**
 * @brief Initialises a fix-sized kqlist.
 *
 * Creates a kqlist, a structure for storing a ring list. Items will be
 * overwritten when the amount of items exceeds the kqlist's capacity. As such,
 * a function to free the data must be provided.
 *
 * @param size Size of the vector.
 * @param free_callback Callback to use to free overwritten items.
 * @param res Optional pointer to recieve the operation result.
 *            May be NULL.
 */
kqlist_t *datasrct_kqlist_init(size_t size, void (*free_callback)(void *),
                               int *res);
/**
 * @brief Gets an item from a kqlist.
 *
 * Reads element index of a kqlist. Saving order not guaranteed.
 *
 * @param to Pointer to target kqlist.
 * @param index Zero-based qlist index.
 * @param res Optional pointer to recieve the operation result.
 *            May be NULL.
 */
void *datasrct_kqlist_get(kqlist_t *to, size_t index, int *res);

/**
 * @brief Pushes an item onto q kqlist.
 *
 * When an item is pushed onto a kqlist, it will be appended at the back if
 * there is capacity, else overwriting whatever is currently at the head and
 * advancing it.
 *
 * @param to Pointer to target kqlist.
 * @param item Item to push onto kqlist.
 * @param res Optional pointer to recieve the operation result.
 *            May be NULL.
 */
void datasrct_kqlist_push(kqlist_t *to, void *item, int *res);
#endif
