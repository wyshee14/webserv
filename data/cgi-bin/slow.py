#!/usr/bin/env python3
import sys
import time

time.sleep(30)
sys.stdout.write("Content-Type: text/plain; charset=utf-8\r\n\r\n")
sys.stdout.write("Finished after sleeping for 30 seconds.\n")
