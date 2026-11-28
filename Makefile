CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2
CPPFLAGS += -Isrc

.PHONY: all test selftest clean

all: snake test_game

snake: src/game.c src/input.c src/main.c src/game.h src/input.h
	$(CC) $(CFLAGS) $(CPPFLAGS) src/game.c src/input.c src/main.c -o $@

test_game: src/game.c tests/test_game.c src/game.h
	$(CC) $(CFLAGS) $(CPPFLAGS) src/game.c tests/test_game.c -o $@

test: test_game
	./test_game

selftest: snake
	./snake --selftest

clean:
	rm -f snake test_game
	del /q snake.exe test_game.exe 2>NUL
