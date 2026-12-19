#!/usr/bin/env python3
import os
import sys

sys.stdout.write("Content-Type: text/plain; charset=utf-8\r\n\r\n")

for name, value in sorted(os.environ.items()):
    sys.stdout.write("{}={!r}\n".format(name, value))
