# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT

ARCH ?= x86-64
CC := microkernel-$(ARCH)-cc
CFLAGS := -std=c17 -O2 -Wall -Wextra -Werror

all: example_echo_server example_echo_dyn

example_echo_server: main.c
	$(CC) $(CFLAGS) -o $@ $<

example_echo_dyn: main.c
	$(CC) --dynamic $(CFLAGS) -o $@ $<

clean:
	rm -f example_echo_server example_echo_dyn

.PHONY: all clean
