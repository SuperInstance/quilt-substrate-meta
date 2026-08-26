# Makefile for quilt-substrate-meta
#
# Targets:
#   make           - build the static library libquilt.a
#   make test      - build and run all tests
#   make prove     - run the algebraic-law prover on built-in derivations
#   make repl      - build the cowboy's campfire REPL (apps/repl)
#   make clean     - remove build artifacts
#
# Variables:
#   CC             - the C compiler (defaults to gcc)
#   CFLAGS         - compiler flags (defaults to -std=c99 -Wall -Wextra -O2)
#   PREFIX         - install prefix (defaults to /usr/local)

CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -O2 -g -Iinclude
LDFLAGS ?=

# The static library.
LIB = libquilt.a
SRCS = src/cell.c src/opcodes.c src/substrate.c src/evolution.c \
       src/derive.c src/prove.c
OBJS = $(SRCS:.c=.o)

# Tests.
TEST_SRCS = tests/test_cell.c tests/test_opcodes.c tests/test_evolution.c \
            tests/test_prove.c tests/test_derive.c tests/test_substrate.c
TEST_BINS = $(TEST_SRCS:.c=)

# The five engineer-guide applications. See apps/README.md.
APPS = apps/kv apps/bus apps/config apps/sixth apps/plugins
APP_BINS = $(APPS)

# Default target.
all: $(LIB)

$(LIB): $(OBJS)
	ar rcs $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Tests.
test: $(TEST_BINS)
	@echo "=== Running cell tests ==="
	./tests/test_cell
	@echo "=== Running opcodes tests ==="
	./tests/test_opcodes
	@echo "=== Running evolution tests ==="
	./tests/test_evolution
	@echo "=== Running prove tests ==="
	./tests/test_prove
	@echo "=== Running derive tests ==="
	./tests/test_derive
	@echo "=== Running substrate tests ==="
	./tests/test_substrate
	@echo ""
	@echo "All tests passed."

$(TEST_BINS): %: %.c $(LIB)
	$(CC) $(CFLAGS) -o $@ $< $(LIB) $(LDFLAGS)

# The algebraic-law prover.
prove: $(LIB) tests/prove_main.c
	$(CC) $(CFLAGS) -o /tmp/prove_main tests/prove_main.c $(LIB) $(LDFLAGS)
	/tmp/prove_main

# The cowboy's campfire — a tiny interactive REPL that exercises
# the substrate's runtime API end-to-end. See apps/README.md.
REPL_BIN = apps/repl
repl: $(LIB) apps/repl.c
	$(CC) $(CFLAGS) -o $(REPL_BIN) apps/repl.c $(LIB) $(LDFLAGS)

# The five engineer-guide applications. See README.md and apps/README.md.
$(APP_BINS): %: %.c $(LIB)
	$(CC) $(CFLAGS) -o $@ $< $(LIB) $(LDFLAGS)

apps: $(APP_BINS)

# Run all five applications to verify they work.
apps-test: apps
	@echo "=== kv ==="
	@echo 'set foo bar' | ./apps/kv
	@echo 'get foo' | ./apps/kv
	@echo "=== bus ==="
	./apps/bus > /dev/null && echo "(bus ran without error)"
	@echo "=== config ==="
	./apps/config > /dev/null && echo "(config ran without error)"
	@echo "=== sixth ==="
	./apps/sixth > /dev/null && echo "(sixth ran without error)"
	@echo "=== plugins ==="
	./apps/plugins > /dev/null && echo "(plugins ran without error)"

clean:
	rm -f $(OBJS) $(LIB) $(TEST_BINS) $(APP_BINS) /tmp/prove_main $(REPL_BIN)

.PHONY: all test prove repl apps apps-test clean
