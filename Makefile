.PHONY: all test test-c test-cpp test-fail coverage clean

CC       ?= gcc
CXX      ?= g++
WARNINGS := -Wall -Wextra -Wpedantic
SANFLAGS := -fsanitize=address,undefined
CRIT_CFLAGS := $(shell pkg-config --cflags criterion)
CRIT_LIBS   := $(shell pkg-config --libs criterion)

CFLAGS   := -I. -std=c23 $(WARNINGS) -ggdb $(SANFLAGS) $(CRIT_CFLAGS)
CXXFLAGS := -I. -std=c++23 $(WARNINGS) -ggdb $(SANFLAGS)

HHEADERS := hcommon.h haste.h hvec.h hlist.h hstack.h hringbuffer.h hmap.h hset.h

# --- Dynamic Criterion Suites (C23) ---
C_TEST_SRCS := \
	test/hvec-test.c \
	test/hstack-test.c \
	test/hringbuffer-test.c \
	test/hlist-test.c \
	test/hmap-test.c \
	test/hset-test.c

C_TEST_BINS := $(C_TEST_SRCS:.c=.out)

# --- Expected Compile-Fail Type-Safety Checks (C23 & C++23) ---
FAIL_TEST_SRCS := \
	test/hvec-fail.c \
	test/hvec-copy-fail.c \
	test/hstack-fail.c \
	test/hringbuffer-fail.c \
	test/hlist-fail.c \
	test/hmap-key-fail.c \
	test/hmap-val-fail.c \
	test/hset-fail.c \
	test/hset-mix-hmap-fail.c

# --- C++23 Multi-TU Smoke Suite ---
CPP_SMOKE_BIN := test/cpp-smoke.out

all: test

test: test-c test-cpp test-fail

test-c: $(C_TEST_BINS)
	@for bin in $(C_TEST_BINS); do \
		echo "=== Running $$bin ==="; \
		./$$bin --verbose=0 || exit 1; \
	done

test/hvec-test.out: test/hvec-test.c $(HHEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(CRIT_LIBS)

test/hstack-test.out: test/hstack-test.c $(HHEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(CRIT_LIBS)

test/hringbuffer-test.out: test/hringbuffer-test.c $(HHEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(CRIT_LIBS)

test/hlist-test.out: test/hlist-test.c $(HHEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(CRIT_LIBS)

test/hmap-test.out: test/hmap-test.c $(HHEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(CRIT_LIBS)

test/hset-test.out: test/hset-test.c $(HHEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(CRIT_LIBS)

test-cpp: $(CPP_SMOKE_BIN)
	@echo "=== Running $(CPP_SMOKE_BIN) ==="
	./$(CPP_SMOKE_BIN)

$(CPP_SMOKE_BIN): test/cpp-smoke.cpp test/cpp-smoke-odr.cpp test/cpp-smoke.hpp $(HHEADERS)
	$(CXX) $(CXXFLAGS) -o $@ test/cpp-smoke.cpp test/cpp-smoke-odr.cpp

test-fail: $(FAIL_TEST_SRCS) $(HHEADERS)
	@echo "=== Checking expected compile-fail tests ==="
	@tmp_obj=$$(mktemp --suffix=.o) && trap "rm --force '$$tmp_obj'" EXIT; \
	for src in $(FAIL_TEST_SRCS); do \
		rm --force "$$tmp_obj"; \
		if $(CC) -x c -c -I. -std=c23 $(WARNINGS) "$$src" -o "$$tmp_obj" >/dev/null 2>&1 && test -s "$$tmp_obj"; then \
			echo "[FAIL] C23 unexpectedly compiled $$src" >&2; \
			exit 1; \
		fi; \
		rm --force "$$tmp_obj"; \
		if $(CXX) -x c++ -c -I. -std=c++23 $(WARNINGS) "$$src" -o "$$tmp_obj" >/dev/null 2>&1 && test -s "$$tmp_obj"; then \
			echo "[FAIL] C++23 unexpectedly compiled $$src" >&2; \
			exit 1; \
		fi; \
		echo "[PASS] rejected $$src (C23 + C++23)"; \
	done

coverage: clean
	$(CC) -I. -std=c23 $(WARNINGS) -O0 -g --coverage $(CRIT_CFLAGS) \
		-o test/coverage-suite.out $(C_TEST_SRCS) $(CRIT_LIBS)
	./test/coverage-suite.out --verbose=0
	gcov -b -c test/*.gcno

clean:
	rm --force test/*.out *.out *.gcno *.gcda *.gcov test/*.gcno test/*.gcda
