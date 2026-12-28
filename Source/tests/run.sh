#!/bin/sh
# Host tests (no PSP needed): gcc with sanitizers.
set -e
cd "$(dirname "$0")/.."
gcc -std=gnu11 -Wall -g -fsanitize=address,undefined -o /tmp/psppad_test tests/test.c \
    src/common/mapping.c src/common/reports.c src/common/control.c src/prx/usbdesc.c
/tmp/psppad_test
