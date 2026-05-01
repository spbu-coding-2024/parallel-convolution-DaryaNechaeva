CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -D_POSIX_C_SOURCE=199309L \
	-Iinclude -Ithird_party/stb -fopenmp
CFLAGS_FAST = $(CFLAGS) -O3 -march=native
LDFLAGS = -lm -fopenmp
TARGET = conv
VPATH = src src/lib benchmarks

SRCS = main.c conv.c cli.c filters.c
OBJS = $(SRCS:.c=.o)

BENCH_DIR = benchmarks
BENCH_BIN = conv_bench

LIB_OBJS = conv.o cli.o filters.o
TEST_SRC = tests/test_conv.c
TEST_BIN = test_runner

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# ── бенчмарк: все объекты с -O3 -march=native ──────────────────────────────
bench_conv.o: src/lib/conv.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

bench_filters.o: src/lib/filters.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

$(BENCH_DIR)/bench_main.o: $(BENCH_DIR)/bench_main.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

$(BENCH_DIR)/benchmark.o: $(BENCH_DIR)/benchmark.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

$(BENCH_BIN): $(BENCH_DIR)/bench_main.o $(BENCH_DIR)/benchmark.o bench_conv.o bench_filters.o
	$(CC) $(CFLAGS_FAST) $^ -o $@ $(LDFLAGS)

bench: $(BENCH_BIN)
	mkdir -p results
	./$(BENCH_BIN) > results/bench.csv
	@echo "Done → results/bench.csv"

# ── остальное ───────────────────────────────────────────────────────────────
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(LIB_OBJS) $(TEST_SRC)
	$(CC) -std=c11 -Wall -Wextra -O0 -g -Iinclude -Ithird_party/stb -fopenmp \
	      $^ -o $@ -lm -lcmocka

results:
	mkdir -p results

clean:
	rm -f $(TARGET) $(BENCH_BIN) $(OBJS) $(BENCH_DIR)/bench_main.o \
	      $(BENCH_DIR)/benchmark.o bench_conv.o bench_filters.o $(TEST_BIN)
	rm -rf results

.PHONY: all test bench clean results
