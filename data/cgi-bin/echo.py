#!/usr/bin/env python3
import os
import sys

length = int(os.environ.get("CONTENT_LENGTH", "0"))
body = sys.stdin.buffer.read(length).decode("utf-8", errors="replace")

print("Content-Type: text/plain\r\n")
print("method:", os.environ.get("REQUEST_METHOD", ""))
print("query:", os.environ.get("QUERY_STRING", ""))
print("body:", body)
