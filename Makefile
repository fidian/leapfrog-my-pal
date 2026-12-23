CFLAGS ?= -O2 -g
override CFLAGS += -std=gnu99 -Wall -Wextra

all: read_flash wipe_flash

read_flash wipe_flash: %: %.c mypal.c mypal.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< mypal.c

test/test: test/test.c mypal.c mypal.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $<

test: all test/test
	./test/test 2>/dev/null
	./test/cli.sh

clean:
	rm -f read_flash wipe_flash test/test

.PHONY: all test clean
