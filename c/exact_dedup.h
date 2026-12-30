#ifndef EXACT_DEDUP_H
#define EXACT_DEDUP_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct ed_set ed_set;
typedef enum { ED_NEW, ED_REPEAT, ED_INVALID, ED_CAPACITY, ED_NOMEM } ed_result;

/* An empty key counts as one entry. NULL key only valid for length zero.
 * On failure the set is unchanged. destroy(NULL) is safe. */
ed_result ed_create(size_t max_keys, size_t max_bytes, ed_set **out);
ed_result ed_add(ed_set *set, const void *key, size_t len);
void ed_destroy(ed_set *set);
#ifdef __cplusplus
}
#endif
#endif
