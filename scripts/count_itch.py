#!/usr/bin/env python3
"""Independent ITCH 5.0 frame counter — reconciliation oracle for parse_itch.

Deliberately written to share NO code with the C++ parser: it walks the
2-byte big-endian length prefixes and tallies the type byte. If the C++
parser and this script agree on every per-type count, the framing logic is
corroborated by two independent implementations.

Usage: count_itch.py <itch_file>
"""
import sys
import struct
from collections import Counter


def main() -> int:
    if len(sys.argv) != 2:
        sys.stderr.write("usage: count_itch.py <itch_file>\n")
        return 2

    path = sys.argv[1]
    counts: Counter[str] = Counter()
    total = 0

    with open(path, "rb") as f:
        # Read in large chunks, but respect frame boundaries by buffering.
        buf = b""
        CHUNK = 1 << 24  # 16 MiB
        eof = False
        while True:
            if not eof and len(buf) < (1 << 23):
                more = f.read(CHUNK)
                if not more:
                    eof = True
                else:
                    buf += more

            # Drain whole frames out of buf.
            i = 0
            n = len(buf)
            while i + 2 <= n:
                msg_len = (buf[i] << 8) | buf[i + 1]
                if msg_len == 0:
                    i += 2
                    continue
                if i + 2 + msg_len > n:
                    break  # need more bytes
                type_byte = buf[i + 2]
                counts[chr(type_byte)] += 1
                total += 1
                i += 2 + msg_len
            buf = buf[i:]

            if eof and len(buf) < 2:
                break
            if eof and i == 0 and len(buf) >= 2:
                # Stuck: leftover partial frame at true EOF.
                msg_len = (buf[0] << 8) | buf[1]
                sys.stderr.write(
                    f"trailing partial frame: need {msg_len}, have {len(buf) - 2}\n"
                )
                break

    for tag in sorted(counts):
        print(f"{tag}  {counts[tag]:>12}")
    print(f"TOTAL  {total:>12}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
