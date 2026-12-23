CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDFLAGS ?=

SRC := src/squadfile.c src/refpack.c src/patch.c src/main.c
BIN := bin/squadpatch

all: $(BIN)

$(BIN): $(SRC) src/squadfile.h src/refpack.h src/patch.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS)

test: $(BIN)
	./tests/run.sh

clean:
	rm -rf bin

.PHONY: all test clean
