# Makefile for the ENCS3390 Monte Carlo Pi project
#
#   make            build ./pi_estimator (optimized)
#   make debug      build with -g -O0 (for gdb)
#   make asan       build with AddressSanitizer (memory errors)
#   make tsan       build with ThreadSanitizer (race conditions)
#   make test       build and run the quick tests (small point counts)
#   make run        run the full benchmark (10^8 points)
#   make experiments  run scripts/run_experiments.sh (saves to results/)
#   make clean      remove build files

CC      := gcc
CFLAGS  := -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -Wshadow -O2 -Iinclude
LDFLAGS := -pthread
LDLIBS  := -lm

TARGET  := pi_estimator
SRC     := $(wildcard src/*.c)
OBJ     := $(patsubst src/%.c,build/%.o,$(SRC))
HDR     := $(wildcard include/*.h)

.PHONY: all debug asan tsan test run experiments clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: src/%.c $(HDR) | build
	$(CC) $(CFLAGS) -pthread -c $< -o $@

build:
	mkdir -p build

debug: CFLAGS := $(filter-out -O2,$(CFLAGS)) -g -O0
debug: clean $(TARGET)

asan: CFLAGS += -g -fsanitize=address,undefined -fno-omit-frame-pointer
asan: LDFLAGS += -fsanitize=address,undefined
asan: clean $(TARGET)

tsan: CFLAGS += -g -fsanitize=thread
tsan: LDFLAGS += -fsanitize=thread
tsan: clean $(TARGET)

test: $(TARGET)
	./tests/run_tests.sh

run: $(TARGET)
	./$(TARGET) --mode benchmark

experiments: $(TARGET)
	./scripts/run_experiments.sh

clean:
	rm -rf build $(TARGET)
