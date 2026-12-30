#include "exact_dedup.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct node {
    struct node *child[2];
    size_t len;
    unsigned height;
    unsigned char key[];
} node;

struct ed_set {
    node *root;
    size_t keys_left, bytes_left;
};

ed_result ed_create(size_t max_keys, size_t max_bytes, ed_set **out)
{
    if (!out) return ED_INVALID;
    *out = NULL;
    if (!max_keys || max_keys > 1000000 || max_bytes > 1073741824) return ED_INVALID;
    ed_set *s = malloc(sizeof *s);
    if (!s) return ED_NOMEM;
    *s = (ed_set){NULL, max_keys, max_bytes};
    *out = s;
    return ED_NEW;
}

static unsigned height(const node *p) { return p ? p->height : 0; }

static void update(node *p)
{
    unsigned a = height(p->child[0]), b = height(p->child[1]);
    p->height = 1 + (a > b ? a : b);
}

/* Bring the child on side d up one level in an AVL tree. */
static node *rotate(node *p, int d)
{
    node *q = p->child[d];
    p->child[d] = q->child[!d];
    q->child[!d] = p;
    update(p);
    update(q);
    return q;
}

static ed_result insert(ed_set *s, node **link, const void *key, size_t len)
{
    node *p = *link;
    if (!p) {
        if (!s->keys_left || len > s->bytes_left || len > SIZE_MAX - sizeof *p)
            return ED_CAPACITY;
        node *fresh = malloc(sizeof *p + len);
        if (!fresh) return ED_NOMEM;
        fresh->child[0] = fresh->child[1] = NULL;
        fresh->height = 1;
        fresh->len = len;
        if (len) memcpy(fresh->key, key, len);
        *link = fresh;
        --s->keys_left;
        s->bytes_left -= len;
        return ED_NEW;
    }
    size_t common = len < p->len ? len : p->len;
    int cmp = common ? memcmp(key, p->key, common) : 0;
    if (!cmp && len == p->len) return ED_REPEAT;
    int d = cmp ? cmp > 0 : len > p->len;
    ed_result result = insert(s, &p->child[d], key, len);
    if (result != ED_NEW) return result;
    update(p);
    if (height(p->child[d]) > height(p->child[!d]) + 1) {
        node *child = p->child[d];
        if (height(child->child[!d]) > height(child->child[d]))
            p->child[d] = rotate(child, !d);
        *link = rotate(p, d);
    }
    return ED_NEW;
}

ed_result ed_add(ed_set *set, const void *key, size_t len)
{
    if (!set || (!key && len)) return ED_INVALID;
    if (len > 1048576) return ED_CAPACITY;
    return insert(set, &set->root, key, len);
}

static void release(node *p)
{
    if (p) {
        release(p->child[0]);
        release(p->child[1]);
        free(p);
    }
}

void ed_destroy(ed_set *set)
{
    if (set) {
        release(set->root);
        free(set);
    }
}
