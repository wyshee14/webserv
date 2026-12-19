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
query = os.environ.get("QUERY_STRING", "")

if method != "GET":
    respond("Expected GET, received {!r}\n".format(method), "405 Method Not Allowed")
else:
    params = parse_qs(query, keep_blank_values=True)
    respond(
        "Method: {}\nQuery string: {}\nParsed query: {}\n".format(
            method, query, json.dumps(params, sort_keys=True)
        )
    )
