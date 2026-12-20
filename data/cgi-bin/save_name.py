#!/usr/bin/env python3
import json
import os
import sys
from urllib.parse import parse_qs


MAX_CONTENT_LENGTH = 4096
MAX_NAME_LENGTH = 100
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DATA_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", "var"))
DATA_FILE = os.path.join(DATA_DIR, "submitted_names.jsonl")


def respond(status, message):
    sys.stdout.write("Status: {}\r\n".format(status))
    sys.stdout.write("Content-Type: text/plain; charset=utf-8\r\n\r\n")
    sys.stdout.write(message)


def bad_name(value):
    return (
        not value
        or len(value) > MAX_NAME_LENGTH
        or any(ord(character) < 32 or ord(character) == 127 for character in value)
    )


if os.environ.get("REQUEST_METHOD", "") != "POST":
    respond("405 Method Not Allowed", "Submit names using POST.\n")
    sys.exit(0)

content_type = os.environ.get("CONTENT_TYPE", "").split(";", 1)[0].strip().lower()
if content_type != "application/x-www-form-urlencoded":
    respond("415 Unsupported Media Type", "Expected form-encoded input.\n")
    sys.exit(0)

try:
    content_length = int(os.environ.get("CONTENT_LENGTH", ""))
except ValueError:
    respond("400 Bad Request", "Invalid CONTENT_LENGTH.\n")
    sys.exit(0)

if content_length < 0:
    respond("400 Bad Request", "Invalid CONTENT_LENGTH.\n")
    sys.exit(0)
if content_length > MAX_CONTENT_LENGTH:
    respond("413 Payload Too Large", "Form data is too large.\n")
    sys.exit(0)

body = sys.stdin.buffer.read(content_length)
if len(body) != content_length:
    respond("400 Bad Request", "Request body ended before CONTENT_LENGTH bytes were read.\n")
    sys.exit(0)

try:
    fields = parse_qs(body.decode("utf-8"), keep_blank_values=True, strict_parsing=True)
except (UnicodeDecodeError, ValueError):
    respond("400 Bad Request", "Invalid form data.\n")
    sys.exit(0)

first_names = fields.get("first_name", [])
last_names = fields.get("last_name", [])
if len(first_names) != 1 or len(last_names) != 1:
    respond("400 Bad Request", "Provide exactly one first_name and one last_name.\n")
    sys.exit(0)

first_name = first_names[0].strip()
last_name = last_names[0].strip()
if bad_name(first_name) or bad_name(last_name):
    respond("400 Bad Request", "Names must be non-empty and at most 100 characters.\n")
    sys.exit(0)

try:
    os.makedirs(DATA_DIR, mode=0o700, exist_ok=True)
    file_descriptor = os.open(
        DATA_FILE, os.O_WRONLY | os.O_APPEND | os.O_CREAT, 0o600
    )
    os.chmod(DATA_FILE, 0o600)
    with os.fdopen(file_descriptor, "a", encoding="utf-8") as name_file:
        name_file.write(
            json.dumps(
                {"first_name": first_name, "last_name": last_name},
                ensure_ascii=False,
            )
            + "\n"
        )
except OSError as error:
    sys.stderr.write("save_name.py: unable to store submitted name: {}\n".format(error))
    respond("500 Internal Server Error", "Could not store the submitted name.\n")
    sys.exit(0)

respond("201 Created", "Name saved.\n")
