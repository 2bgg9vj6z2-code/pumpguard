# Host build + tests (any POSIX/gcc). QNX build is in qnx/Makefile.qcc
CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -O2
test: tests/test_core
	./tests/test_core
tests/test_core: tests/test_core.c core/pumpcore.c core/pumpcore.h
	$(CC) $(CFLAGS) -o $@ tests/test_core.c core/pumpcore.c
clean:
	rm -f tests/test_core
.PHONY: test clean
