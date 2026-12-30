#include "exact_dedup.h"
#include "../filter.h"

static int add(void *s, const char *key, size_t n) {
    switch (ed_add(s, key, n)) {
        case ED_NEW: return 1;
        case ED_REPEAT: return 0;
        case ED_CAPACITY: return -2;
        default: return -1;
    }
}

static int run(size_t count, size_t bytes) {
    ed_set *s;
    if (ed_create(count, bytes, &s) != ED_NEW) return 1;
    int result = filter_records(s, add);
    ed_destroy(s);
    return result;
}
