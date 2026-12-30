#ifndef EXACT_FILTER_H
#define EXACT_FILTER_H
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static int limit_arg(const char *p, size_t max, size_t *out) {
    if (!*p || (*p == '0' && p[1])) return 0;
    size_t n = 0;
    for (; *p; ++p) {
        if (*p < '0' || *p > '9') return 0;
        size_t digit = (size_t)(*p - '0');
        if (n > (max - digit) / 10) return 0;
        n = n * 10 + digit;
    }
    *out = n;
    return 1;
}

static int filter_records(void *ctx, int (*add)(void *, const char *, size_t)) {
    const size_t cap = 1048576;
    char *key = (char *)malloc(cap);
    if (!key) return 1;
    size_t n = 0;
    int rc = 0;
    for (;;) {
        int c = getchar();
        if (c == EOF && ferror(stdin)) { rc = 1; break; }
        if (c == EOF && n == 0) break;
        if (c != EOF && c != '\n') {
            if (n == cap) { rc = 2; break; }
            ((unsigned char *)key)[n++] = (unsigned char)c;
            continue;
        }
        int result = add(ctx, key, n);
        if (result < 0) { rc = -result; break; }
        if (result && (fwrite(key, 1, n, stdout) != n || putchar('\n') == EOF)) {
            rc = 1;
            break;
        }
        n = 0;
        if (c == EOF) break;
    }
    free(key);
    if (fflush(stdout)) return 1;
    return rc;
}

static int run(size_t count, size_t bytes);

int main(int argc, char **argv) {
    size_t count = 1000000, bytes = 67108864;
    if (argc > 3 || (argc >= 2 && !limit_arg(argv[1], 1000000, &count)) ||
        !count || (argc == 3 && !limit_arg(argv[2], 1073741824, &bytes))) {
        fputs("Usage: dedup [MAX_KEYS [MAX_BYTES]]\n", stderr);
        return 2;
    }
#ifdef _WIN32
    if (_setmode(_fileno(stdin), _O_BINARY) < 0 || _setmode(_fileno(stdout), _O_BINARY) < 0)
        return 1;
#endif
    int status = run(count, bytes);
    if (status) fputs(status == 2 ? "record or set capacity exceeded\n" :
                      "allocation or I/O failure\n", stderr);
    return status;
}
#endif
