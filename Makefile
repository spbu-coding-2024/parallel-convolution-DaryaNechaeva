CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -D_POSIX_C_SOURCE=200809L \
         -Iinclude -Ithird_party/stb -fopenmp -pthread
CFLAGS_FAST = $(CFLAGS) -O3 -march=native
CFLAGS_TEST = -std=c11 -Wall -Wextra -O0 -g -D_POSIX_C_SOURCE=200809L \
              -Iinclude -Ithird_party/stb -fopenmp -pthread
LDFLAGS = -lm -fopenmp -pthread
TARGET = conv

VPATH = src src/lib benchmarks

SRCS = main.c conv.c cli.c filters.c imgio.c pipeline.c queue.c
OBJS = $(SRCS:.c=.o)

BENCH_DIR = benchmarks
BENCH_BIN = conv_bench

LIB_OBJS = conv.o cli.o filters.o imgio.o pipeline.o queue.o
TEST_SRC  = tests/test_conv.c
TEST_BIN  = test_runner

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

bench_conv.o: src/lib/conv.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

bench_filters.o: src/lib/filters.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

bench_imgio.o: src/lib/imgio.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

bench_pipeline.o: src/lib/pipeline.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

bench_queue.o: src/lib/queue.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

$(BENCH_DIR)/bench_main.o: $(BENCH_DIR)/bench_main.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

$(BENCH_DIR)/benchmark.o: $(BENCH_DIR)/benchmark.c
	$(CC) $(CFLAGS_FAST) -c $< -o $@

$(BENCH_BIN): $(BENCH_DIR)/bench_main.o $(BENCH_DIR)/benchmark.o \
              bench_conv.o bench_filters.o \
              bench_imgio.o bench_pipeline.o bench_queue.o
	$(CC) $(CFLAGS_FAST) $^ -o $@ $(LDFLAGS)

bench: $(BENCH_BIN)
	mkdir -p results
	./$(BENCH_BIN) conv > results/bench.csv
	@echo "Done: results/bench.csv"

bench_pipeline: $(BENCH_BIN)
	mkdir -p results
	./$(BENCH_BIN) pipeline > results/bench_pipeline.csv
	@echo "Done: results/bench_pipeline.csv"

bench_all: bench bench_pipeline
	python3 $(BENCH_DIR)/plot.py results/bench.csv results/bench_pipeline.csv
	@echo "Plots saved to results/"

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(LIB_OBJS) $(TEST_SRC)
	$(CC) $(CFLAGS_TEST) $^ -o $@ -lm -lcmocka

results:
	mkdir -p results

clean:
	rm -f $(TARGET) $(BENCH_BIN) $(OBJS) \
	      $(BENCH_DIR)/bench_main.o $(BENCH_DIR)/benchmark.o \
	      bench_conv.o bench_filters.o bench_imgio.o \
	      bench_pipeline.o bench_queue.o $(TEST_BIN)
	rm -rf results *.o

.PHONY: all test bench bench_pipeline bench_all clean results
