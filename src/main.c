/*
 * snake — a terminal Snake game in C99.
 *
 *   snake                 play (24x16 board)
 *   snake --speed 80      faster ticks (ms per step, default 110)
 *   snake --seed 42       repeatable food placement
 *   snake --selftest      run the logic headlessly and exit 0/1
 */
#include "game.h"
#include "input.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ board -- */

static void draw(const game *g, int best)
{
    int x, y;

    printf("\x1b[H");
    printf("  score %-6d best %-6d\x1b[K\n\n", g->score, best);
    printf("  +");
    for (x = 0; x < BOARD_WIDTH; x++) putchar('-');
    printf("+\x1b[K\n");

    for (y = 0; y < BOARD_HEIGHT; y++) {
        printf("  |");
        for (x = 0; x < BOARD_WIDTH; x++) {
            switch (game_cell(g, x, y)) {
            case CELL_HEAD: fputs("\x1b[92m@\x1b[0m", stdout); break;
            case CELL_BODY: fputs("\x1b[32mo\x1b[0m", stdout); break;
            case CELL_FOOD: fputs("\x1b[91m*\x1b[0m", stdout); break;
            default:        putchar(' ');                     break;
            }
        }
        printf("|\x1b[K\n");
    }

    printf("  +");
    for (x = 0; x < BOARD_WIDTH; x++) putchar('-');
    printf("+\x1b[K\n\n");

    if (g->state == GAME_DEAD) {
        printf("  \x1b[91mGAME OVER\x1b[0m — you scored %d.  r restart  q quit\x1b[K\n", g->score);
    } else if (g->state == GAME_WON) {
        printf("  \x1b[92mPERFECT\x1b[0m — the board is full!  r restart  q quit\x1b[K\n");
    } else {
        printf("  move: arrows or wasd    p pause    r restart    q quit\x1b[K\n");
    }
    fflush(stdout);
}

/* ------------------------------------------------------------------- play -- */

static int play(int speed_ms, unsigned seed)
{
    game g;
    int running = 1;
    int paused = 0;
    int best = 0;
    int tick = 0;

    game_init(&g, seed);

    fputs("\x1b[2J\x1b[?25l", stdout);          /* clear, hide cursor */

    while (running) {
        int key = input_poll();

        switch (key) {
        case KEY_QUIT:
            running = 0;
            continue;
        case KEY_RESTART:
            if (g.score > best) best = g.score;
            game_init(&g, seed);
            paused = 0;
            tick = 0;
            continue;
        case KEY_PAUSE:
            paused = !paused;
            break;
        case KEY_UP:    game_set_direction(&g, DIR_UP);    break;
        case KEY_DOWN:  game_set_direction(&g, DIR_DOWN);  break;
        case KEY_LEFT:  game_set_direction(&g, DIR_LEFT);  break;
        case KEY_RIGHT: game_set_direction(&g, DIR_RIGHT); break;
        default: break;
        }

        if (!paused) {
            /* Step on a fixed cadence, but keep polling input in between. */
            tick += 10;
            if (tick >= speed_ms) {
                tick = 0;
                game_step(&g);
            }
        }

        if (g.score > best) best = g.score;
        draw(&g, best);
        sleep_ms(10);
    }

    return 0;
}

/* --------------------------------------------------------------- selftest -- */

/* Greedy policy: move toward the food, preferring an axis that is legal. */
static direction choose_move(const game *g)
{
    point head = g->body[0];
    int dx = g->food.x - head.x;
    int dy = g->food.y - head.y;
    direction candidates[4];
    int count = 0, i;

    if (dx > 0) candidates[count++] = DIR_RIGHT;
    if (dx < 0) candidates[count++] = DIR_LEFT;
    if (dy > 0) candidates[count++] = DIR_DOWN;
    if (dy < 0) candidates[count++] = DIR_UP;
    if (count == 0) return g->dir;

    for (i = 0; i < count; i++) {
        point next = g->body[0];
        switch (candidates[i]) {
        case DIR_UP:    next.y--; break;
        case DIR_DOWN:  next.y++; break;
        case DIR_LEFT:  next.x--; break;
        case DIR_RIGHT: next.x++; break;
        }
        if (next.x >= 0 && next.y >= 0 && next.x < BOARD_WIDTH && next.y < BOARD_HEIGHT) {
            return candidates[i];
        }
    }
    return g->dir;
}

static int check_invariants(const game *g)
{
    int i, j;

    if (g->length < 1 || g->length > MAX_CELLS) return 0;
    for (i = 0; i < g->length; i++) {
        if (g->body[i].x < 0 || g->body[i].y < 0 ||
            g->body[i].x >= BOARD_WIDTH || g->body[i].y >= BOARD_HEIGHT) {
            return 0;
        }
        for (j = i + 1; j < g->length; j++) {
            if (g->body[i].x == g->body[j].x && g->body[i].y == g->body[j].y) return 0;
        }
        if (g->state == GAME_RUNNING &&
            g->body[i].x == g->food.x && g->body[i].y == g->food.y) {
            return 0;
        }
    }
    return 1;
}

static int selftest(void)
{
    int games_played, total_steps = 0, failures = 0;

    for (games_played = 0; games_played < 200; games_played++) {
        game g;
        int steps = 0;

        game_init(&g, (unsigned)(games_played + 1));
        if (!check_invariants(&g)) failures++;

        while (g.state == GAME_RUNNING && steps < 800) {
            int before = g.length;
            game_set_direction(&g, choose_move(&g));
            game_step(&g);
            steps++;
            total_steps++;
            if (!check_invariants(&g)) {
                failures++;
                break;
            }
            if (g.length < before) {
                failures++;
                break;
            }
        }
    }

    printf("selftest: %d games, %d ticks, %d failure(s)\n",
           games_played, total_steps, failures);
    return failures == 0 ? 0 : 1;
}

/* ------------------------------------------------------------------- main -- */

int main(int argc, char **argv)
{
    int speed = 110;
    unsigned seed = 1;
    int want_selftest = 0;
    int i;
    int status;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--selftest") == 0) {
            want_selftest = 1;
        } else if (strcmp(argv[i], "--speed") == 0) {
            if (i + 1 >= argc) {
                fputs("snake: --speed needs a number of milliseconds\n", stderr);
                return 2;
            }
            speed = atoi(argv[++i]);
            if (speed < 20) speed = 20;
            if (speed > 1000) speed = 1000;
        } else if (strcmp(argv[i], "--seed") == 0) {
            if (i + 1 >= argc) {
                fputs("snake: --seed needs a number\n", stderr);
                return 2;
            }
            seed = (unsigned)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            fputs("usage: snake [--speed MS] [--seed N] [--selftest]\n", stdout);
            return 0;
        } else {
            fprintf(stderr, "snake: unknown option %s\n", argv[i]);
            return 2;
        }
    }

    if (want_selftest) return selftest();

    input_begin();
    status = play(speed, seed);
    input_end();

    fputs("\x1b[?25h\x1b[0m\n", stdout);       /* show cursor, reset colours */
    return status;
}