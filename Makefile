CC = gcc
CFLAGS ?= -Wall -Wextra -g
CFLAGS += -std=gnu11

BIN = myGit
LIB_SRC = $(filter-out src/mygit.c,$(wildcard src/*.c))
LIB_OBJ = $(LIB_SRC:src/%.c=obj/%.o)
HEADERS = $(wildcard include/*.h)

all: $(BIN)

$(BIN): $(LIB_OBJ) obj/mygit.o
	$(CC) $(CFLAGS) -o $@ $^

obj/%.o: src/%.c $(HEADERS) | obj
	$(CC) $(CFLAGS) -c $< -o $@

obj:
	mkdir -p obj

tests/test_units: tests/test_units.c $(LIB_OBJ) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_units.c $(LIB_OBJ)

test: $(BIN) tests/test_units
	./tests/test_units
	sh tests/scenario.sh

clean:
	rm -rf obj $(BIN) $(BIN).exe tests/test_units tests/test_units.exe

.PHONY: all test clean
