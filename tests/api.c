#include "../c/exact_dedup.h"
#include <assert.h>
int main(void) {
    ed_set *s = NULL;
    assert(ed_create(0, 1, &s) == ED_INVALID && s == NULL);
    assert(ed_create(4, 3, &s) == ED_NEW);
    assert(ed_add(s, NULL, 1) == ED_INVALID);
    assert(ed_add(s, NULL, 0) == ED_NEW);
    char sample[] = "ab";
    assert(ed_add(s, sample, 2) == ED_NEW);
    sample[1] = 'c';
    assert(ed_add(s, sample, 2) == ED_CAPACITY);
    assert(ed_add(s, "ab", 2) == ED_REPEAT);
    assert(ed_add(s, "a", 1) == ED_NEW);
    assert(ed_add(s, "", 0) == ED_REPEAT);
    ed_destroy(s);
    ed_destroy(NULL);
}
