"""Deterministic binary reference tests. Optional --bench uses 200,000 rows."""
from pathlib import Path
import random
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
APPS = [[ROOT / "build/dedup-c"], [ROOT / "build/dedup-cpp"],
        [sys.executable, ROOT / "python/filter_cli.py"]]


def run(app, data, status, args=()):
    p = subprocess.run(app + list(map(str, args)), capture_output=True, input=data, timeout=45)
    if p.returncode != status or bool(p.stderr) != bool(status):
        raise AssertionError((app, args, p.returncode, p.stderr[:250]))
    return p.stdout


def reference(data):
    records = data.split(b"\n")
    if not records[-1]:
        records.pop()
    return b"".join(s + b"\n" for s in dict.fromkeys(records))


def test():
    sys.path.insert(0, str(ROOT / "python"))
    from exact_dedup import Seen
    seen = Seen(2, 3)
    assert seen.add(b"ab")
    for bad, error in [(b"ac", OverflowError), ("ab", TypeError)]:
        try:
            seen.add(bad)
            raise AssertionError("expected failure")
        except error:
            pass
    assert not seen.add(b"ab") and seen.add(b"a")
    rng = random.Random(305)
    keys = [bytes(rng.choices(range(256), k=rng.randrange(0, 120))).replace(b"\n", b"$")
            for _ in range(500)]
    sorted_keys = [str(i).zfill(6).encode() for i in range(30000)]
    cases = [b"", b"\n\n", b"\x00\n\x00\n\x00x\n", b"\xff\n\xff\n\nA", b"a\r\na\na\r",
             b"alpha\nalpha\nbeta", b"\na\n\n", b"x"*1048576, b"y"*1048576+b"\n",
             b"\n".join(sorted_keys*2), b"\n".join(sorted_keys[::-1]*2)]
    cases += [b"\n".join(rng.choices(keys, k=1500)) for _ in range(8)]
    for app in APPS:
        for case in cases:
            got = run(app, case, 0)
            if got != reference(case) or run(app, got, 0) != got:
                raise AssertionError(("wrong dedup or not idempotent", app, len(case)))
        for args in [(0,), (1000001,), ("+2",), ("01",), (4, 1073741825), (1, 2, 3)]:
            assert run(app, b"a", 2, args) == b""
        assert run(app, b"x"*1048577, 2) == b""
        assert run(app, b"a\na\na\n", 0, (1, 1)) == b"a\n"
        assert run(app, b"\n\n", 0, (1, 0)) == b"\n"
        assert run(app, b"ab\ncd", 2, (3, 3)) == b"ab\n"
        assert run(app, b"a\nb\nc", 2, (2,)) == b"a\nb\n"
    print("All three passed. 19 content fixtures with replay and 11 argument/boundary cases each.")


def bench():
    data = b"".join(f"line-{i % 80000:07d}\n".encode() for i in range(200000))
    expected = reference(data)
    for lang, cmd in zip(("C", "C++", "Python"), APPS):
        start = time.perf_counter()
        result = run(cmd, data, 0)
        elapsed = time.perf_counter() - start
        if result != expected:
            raise AssertionError(lang)
        print(f"{lang}: {len(data)} input bytes, 200000 rows, 80000 unique in {elapsed:.4f} s")


if __name__ == "__main__":
    if not __debug__:
        sys.exit("Run without Python -O")
    bench() if sys.argv[1:] == ["--bench"] else test()
