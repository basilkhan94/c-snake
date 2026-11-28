# c-snake

A **terminal Snake game in C99**, split into a pure game-logic module and a thin
terminal layer. Because the logic has no I/O, it is fully testable — and it is:
the test suite runs **1253 checks** and `--selftest` plays **200 games** to
verify the engine never violates its own invariants.

## Features

- 24 × 16 board, rendered with colour + ANSI escapes
- Arrows **and** WASD, `p` pause, `r` restart, `q`/Esc quit
- Deterministic RNG seeded with `--seed` (repeatable food placement)
- Back-wall and self-collision with the correct "tail vacates its cell" rule
- Headless `--selftest`: 200 games, ~14k ticks, zero invariant failures
- Windows (conio) and POSIX (termios) input backends
- Zero warnings under `-std=c99 -Wall -Wextra`

## Build

```sh
make            # builds ./snake and ./test_game
make test
make selftest
make clean
```

Or by hand:

```sh
gcc -std=c99 -Wall -Wextra -O2 -Isrc src/game.c src/input.c src/main.c -o snake
gcc -std=c99 -Wall -Wextra -O2 -Isrc src/game.c tests/test_game.c -o test_game
```

## Play

```
snake                 play at normal speed
snake --speed 80      faster (ms per step; lower = faster)
snake --seed 42       repeatable food layout
snake --selftest      run the headless engine check
```

Controls: **arrows** or **wasd** to move, **p** pause, **r** restart, **q** quit.

## Layout

| File | Role |
|------|------|
| `src/game.h` `src/game.c` | Pure logic: board, movement, food, collisions, scoring |
| `src/input.h` `src/input.c` | Non-blocking keyboard + sleep (Windows/POSIX) |
| `src/main.c` | Renderer, input loop, `--selftest` |

## Tests

`tests/test_game.c` checks initialisation, movement, eating, growth without
food, wall collision, direction rules (no reversals), self-collision, moving
into the vacating tail cell, cell kinds, food never spawning on the body
(across 100 seeds), the full-board win, and that stepping after death is inert.

The `--selftest` mode additionally drives 200 seeded games with a greedy policy
and asserts invariants after **every** tick (in-bounds, no self-overlap, no food
under the snake, length never shrinks).

```
$ ./test_game
1253 checks, 0 failure(s)
$ ./snake --selftest
selftest: 200 games, 14307 ticks, 0 failure(s)
```

## License

MIT — see [LICENSE](LICENSE).
