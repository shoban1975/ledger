CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2 -Iinclude -I.

LIB_SRCS = ledger.c legacy_dump.c
LIB_OBJS = $(LIB_SRCS:.c=.o)

all: ledger_run test_ledger

ledger_run: main.o $(LIB_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

test_ledger: tests/test_ledger.o $(LIB_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c ledger.h
	$(CC) $(CFLAGS) -c -o $@ $<

tests/%.o: tests/%.c ledger.h
	$(CC) $(CFLAGS) -c -o $@ $<

test: test_ledger
	./test_ledger

clean:
	rm -f *.o tests/*.o ledger_run test_ledger

.PHONY: all test clean
