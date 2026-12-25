#!/usr/bin/env python3
import sys

BODY_SIZE = 1024 * 1024
CHUNK_SIZE = 16 * 1024

sys.stdout.buffer.write(
    "Content-Type: text/plain; charset=utf-8\r\n"
    "Content-Length: {}\r\n"
    "\r\n".format(BODY_SIZE).encode("ascii")
)

chunk = b"x" * CHUNK_SIZE
for _ in range(BODY_SIZE // CHUNK_SIZE):
    sys.stdout.buffer.write(chunk)
sys.stdout.buffer.flush()
