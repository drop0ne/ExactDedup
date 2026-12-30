#include "exact_dedup.hpp"
#include "../filter.h"

static int add(void *s, const char *key, size_t n) {
    try {
        return static_cast<exact_dedup::Seen *>(s)->add({key, n}) ? 1 : 0;
    } catch (const std::length_error &) { return -2; }
      catch (const std::bad_alloc &) { return -1; }
}

static int run(size_t count, size_t bytes) {
    try {
        exact_dedup::Seen s(count, bytes);
        return filter_records(&s, add);
    } catch (const std::exception &) { return 1; }
}
