#!/usr/bin/env python3
import sys

body = sys.stdin.buffer.read()

sys.stdout.write("Content-Type: text/plain; charset=utf-8\r\n\r\n")
sys.stdout.write("Read {} bytes until stdin EOF:\n".format(len(body)))
sys.stdout.write(repr(body) + "\n")
