"""Exact first-occurrence deduplication over byte keys. No I/O on import."""


class Seen:
    def __init__(self, max_keys=1_000_000, max_bytes=67_108_864):
        if type(max_keys) is not int or type(max_bytes) is not int:
            raise TypeError("integer limits required")
        if not 1 <= max_keys <= 1_000_000 or not 0 <= max_bytes <= 1_073_741_824:
            raise ValueError("invalid deduplication capacity")
        self._max_keys = max_keys
        self._left = max_bytes
        self._keys = set()

    def add(self, key: bytes) -> bool:
        """Return True once per distinct key. Fail closed when capacity runs out."""
        if type(key) is not bytes:
            raise TypeError("expected bytes")
        if len(key) > 1_048_576:
            raise OverflowError("record too large")
        if key in self._keys:
            return False
        if len(self._keys) >= self._max_keys or len(key) > self._left:
            raise OverflowError("unique record budget exhausted")
        remaining = self._left - len(key)
        self._keys.add(key)
        self._left = remaining
        return True
