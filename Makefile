CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude

.PHONY: all test clean

all: microgrid-sched

microgrid-sched: src/main.c src/microgrid_sched.c include/microgrid_sched.h
	$(CC) $(CFLAGS) src/main.c src/microgrid_sched.c -o microgrid-sched

test: tests/test_microgrid_sched.c src/microgrid_sched.c include/microgrid_sched.h
	$(CC) $(CFLAGS) tests/test_microgrid_sched.c src/microgrid_sched.c -o test_microgrid_sched
	./test_microgrid_sched

clean:
	rm -f microgrid-sched test_microgrid_sched
	rm -rf build
