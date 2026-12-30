import re
import sys
from exact_dedup import Seen


def run(args, source, output):
    if len(args) > 2 or not all(re.fullmatch(r"0|[1-9][0-9]{0,9}", s) for s in args):
        raise ValueError("usage: dedup [MAX_KEYS [MAX_BYTES]]")
    seen = Seen(*map(int, args))
    while True:
        record = source.readline(1048578)
        if not record:
            break
        data = record.removesuffix(b"\n")
        if seen.add(data):
            output.write(data + b"\n")
    output.flush()


if __name__ == "__main__":
    try:
        run(sys.argv[1:], sys.stdin.buffer, sys.stdout.buffer)
    except (ValueError, OverflowError) as exc:
        print(exc, file=sys.stderr)
        sys.exit(2)
    except (MemoryError, OSError) as exc:
        print("I/O or allocation failure", exc, file=sys.stderr)
        try:
            sys.stdout.buffer.close()
        except OSError:
            pass
        sys.exit(1)
