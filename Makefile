CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -D_POSIX_C_SOURCE=199309L \
-Iinclude -Ithird_party/stb -fopenmp
LDFLAGS = -lm -fopenmp
TARGET = conv
VPATH = src src/lib
SRCS = main.c conv.c cli.c filters.c

OBJS = $(SRCS:.c=.o)

LIB_OBJS = conv.o cli.o filters.o
TEST_SRC = tests/test_conv.c
TEST_BIN = test_runner

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(LIB_OBJS) $(TEST_SRC)
	$(CC) -std=c11 -Wall -Wextra -O0 -g -Iinclude -Ithird_party/stb -fopenmp \
	      $^ -o $@ -lm -lcmocka

clean:
	rm -f $(TARGET) $(OBJS) $(TEST_BIN)

.PHONY: all test clean
