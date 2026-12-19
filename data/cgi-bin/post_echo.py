#!/usr/bin/env python3
import json
import os
import sys
from urllib.parse import parse_qs


def respond(body, status=None):
    if status:
        sys.stdout.write("Status: {}\r\n".format(status))
    sys.stdout.write("Content-Type: text/plain; charset=utf-8\r\n\r\n")
    sys.stdout.write(body)


method = os.environ.get("REQUEST_METHOD", "")
if method != "POST":
    respond("Expected POST, received {!r}\n".format(method), "405 Method Not Allowed")
    sys.exit(0)

try:
    content_length = int(os.environ.get("CONTENT_LENGTH", "0"))
    if content_length < 0:
        raise ValueError
except ValueError:
    respond("Invalid CONTENT_LENGTH\n", "400 Bad Request")
    sys.exit(0)

body_bytes = sys.stdin.buffer.read(content_length)
if len(body_bytes) != content_length:
    respond("Request body ended before CONTENT_LENGTH bytes were read\n", "400 Bad Request")
    sys.exit(0)

body = body_bytes.decode("utf-8", errors="replace")
content_type = os.environ.get("CONTENT_TYPE", "")
form = parse_qs(body, keep_blank_values=True) if content_type.startswith(
    "application/x-www-form-urlencoded"
) else {}

respond(
    "Method: {}\nContent-Type: {}\nContent-Length: {}\nBody: {!r}\nForm: {}\n".format(
        method,
        content_type,
        content_length,
        body,
        json.dumps(form, sort_keys=True),
    )
)
