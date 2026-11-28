/*
 * snake — pure game logic, no terminal code. Everything here is deterministic
 * for a given seed, which is what makes the tests possible.
 */
#ifndef SNAKE_GAME_H
#define SNAKE_GAME_H

#define BOARD_WIDTH  24
#define BOARD_HEIGHT 16
#define MAX_CELLS    (BOARD_WIDTH * BOARD_HEIGHT)

typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} direction;

typedef enum {
    GAME_RUNNING,
    GAME_DEAD,
    GAME_WON
} game_state;

typedef enum {
    CELL_EMPTY = 0,
    CELL_BODY,
    CELL_HEAD,
    CELL_FOOD
} cell_kind;

typedef struct {
    int x;
    int y;
} point;

typedef struct {
    point body[MAX_CELLS];   /* body[0] is the head */
    int length;
    direction dir;
    point food;
    int score;
    int grow;                /* pending growth from eaten food */
    game_state state;
    unsigned rng;
} game;

void game_init(game *g, unsigned seed);

/* Turn the snake. Reversing into itself is ignored. */
void game_set_direction(game *g, direction dir);

/* Advance one tick. Returns 1 while the game continues. */
int game_step(game *g);

/* Place food on a random free cell. Returns 0 if the board is full. */
int game_place_food(game *g);

/* What is drawn at this cell. */
cell_kind game_cell(const game *g, int x, int y);

#endif /* SNAKE_GAME_H */