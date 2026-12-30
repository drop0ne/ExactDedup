# ExactDedup 0.1.0

**Copyright © 2026 Jacob Dougherty. All rights reserved.**

This code is public for researchers and testers. For licensing and permissions,
contact [drop0ne@outlook.com](mailto:drop0ne@outlook.com). I’m open to fair,
good-faith proposals. [Read the full notice](LICENSE).

Keep the first occurrence of each byte record, preserving order. This is exact
equality including length. No lossy fingerprint determines whether to drop a row.
All three implementations use only standard libraries and run offline.

## Run

From this directory, use Make, C11, C++17 and Python 3.9 or newer. Python also
works without a compiler. Each example prints apple and pear once.

~~~sh
make
printf 'apple\npear\napple\n' | ./build/dedup-c
printf 'apple\npear\napple\n' | ./build/dedup-cpp
printf 'apple\npear\napple\n' | python3 python/filter_cli.py
make test
python3 tests/check.py --bench
~~~

Each filter accepts optional positional arguments MAX_KEYS then MAX_BYTES.
Use unsigned decimal digits without leading zeroes. Defaults are 1,000,000
unique keys and 67,108,864 unique payload bytes. Limits are 1 through 1,000,000
keys, zero through 1,073,741,824 payload bytes and 1,048,576 bytes per key.
The byte budget counts the first copy only. Tree or set overhead is additional.
Revisiting a key is allowed even when full. A new key over budget fails instead
of evicting older keys. For large datasets, route by complete key to stable
shards first and deduplicate one shard at a time. Keep the shard count fixed.
Preserving global order across shards requires tracking original row numbers.

Input is LF-delimited binary. Accept a nonempty unterminated last record. Emit
one LF per retained record. Empty records, CR, NUL, case and whitespace are
significant. Use RecordStream --emit first for UTF-8 and CRLF handling if
desired. Exit 0 means success, 1 indicates allocation or I/O failure, and 2
indicates bad settings or a limit. Partial prior output may exist. Accept
staged output only after a successful exit.

## Embed

- C11 uses c/exact_dedup.h and c/exact_dedup.c. Create an ed_set pointer with
  ed_create(max_keys, max_bytes, &s), expecting ED_NEW. For each ed_add(s,
  key, length) keep ED_NEW and drop ED_REPEAT. Handle ED_INVALID, ED_CAPACITY
  and ED_NOMEM. Call ed_destroy(s) when finished. NULL data requires zero length.
- C++17 needs only cpp/exact_dedup.hpp. Construct exact_dedup::Seen s(count,
  bytes). Call s.add(string_view). True means keep. Handle invalid_argument,
  length_error and bad_alloc. Use explicit lengths for embedded NULs.
- Python needs only python/exact_dedup.py. Import Seen and create one instance
  per run. Call seen.add(b"apple"). Handle TypeError, ValueError, OverflowError
  and MemoryError. Use a single thread per instance in every language.

Native libraries copy new keys into balanced trees. Python retains immutable
bytes in a set. State is in RAM and is discarded at shutdown. Approximate or
semantic deduplication and persistence are outside this version.

## Verification and history

0.1.0 · December 30, 2026 · First release. The regression command
tests each API, binary fixtures, sorted and reversed input, repeat filtering,
memory limits and input boundaries. To test native code with GCC sanitizers,
run make clean, then run the following command and rebuild normally afterwards.

~~~sh
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
make test FLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie'
~~~

One Linux x86-64 run over 200,000 synthetic rows, 80,000 unique, including
process and pipe costs, took 0.143 s in C, 0.168 s in C++ and 0.234 s in Python.
Timings vary by host.
