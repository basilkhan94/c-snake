#include "game.h"

#include <string.h>

static int cells_equal(point a, point b)
{
    return a.x == b.x && a.y == b.y;
}

static int is_opposite(direction a, direction b)
{
    return (a == DIR_UP && b == DIR_DOWN) || (a == DIR_DOWN && b == DIR_UP) ||
           (a == DIR_LEFT && b == DIR_RIGHT) || (a == DIR_RIGHT && b == DIR_LEFT);
}

static unsigned next_random(game *g)
{
    /* Classic LCG. Good enough for food placement, and it repeats exactly. */
    g->rng = g->rng * 1103515245u + 12345u;
    return (g->rng >> 16) & 0x7FFFu;
}

void game_init(game *g, unsigned seed)
{
    int cx = BOARD_WIDTH / 2;
    int cy = BOARD_HEIGHT / 2;

    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 1u;
    g->dir = DIR_RIGHT;
    g->state = GAME_RUNNING;
    g->score = 0;
    g->grow = 0;

    /* Head at centre, three segments trailing to the left. */
    g->length = 3;
    g->body[0].x = cx;
    g->body[0].y = cy;
    g->body[1].x = cx - 1;
    g->body[1].y = cy;
    g->body[2].x = cx - 2;
    g->body[2].y = cy;

    game_place_food(g);
}

int game_place_food(game *g)
{
    int free_cells = MAX_CELLS - g->length;
    int target;
    int x, y, seen = 0;

    if (free_cells <= 0) {
        g->state = GAME_WON;
        g->food.x = -1;
        g->food.y = -1;
        return 0;
    }

    target = (int)(next_random(g) % (unsigned)free_cells);

    for (y = 0; y < BOARD_HEIGHT; y++) {
        for (x = 0; x < BOARD_WIDTH; x++) {
            point p;
            int i, occupied = 0;

            p.x = x;
            p.y = y;
            for (i = 0; i < g->length; i++) {
                if (cells_equal(g->body[i], p)) {
                    occupied = 1;
                    break;
                }
            }
            if (occupied) continue;

            if (seen == target) {
                g->food = p;
                return 1;
            }
            seen++;
        }
    }

    /* Should not happen: free_cells was positive. */
    g->food.x = -1;
    g->food.y = -1;
    return 0;
}

cell_kind game_cell(const game *g, int x, int y)
{
    int i;
    point p;

    p.x = x;
    p.y = y;

    if (g->state != GAME_WON && g->food.x == x && g->food.y == y) return CELL_FOOD;
    for (i = 0; i < g->length; i++) {
        if (cells_equal(g->body[i], p)) return i == 0 ? CELL_HEAD : CELL_BODY;
    }
    return CELL_EMPTY;
}

void game_set_direction(game *g, direction dir)
{
    if (dir == g->dir) return;
    if (is_opposite(dir, g->dir)) return;
    g->dir = dir;
}

static point head_after_move(const game *g)
{
    point head = g->body[0];

    switch (g->dir) {
    case DIR_UP:    head.y--; break;
    case DIR_DOWN:  head.y++; break;
    case DIR_LEFT:  head.x--; break;
    case DIR_RIGHT: head.x++; break;
    }
    return head;
}

static int hits_wall(point p)
{
    return p.x < 0 || p.y < 0 || p.x >= BOARD_WIDTH || p.y >= BOARD_HEIGHT;
}

static int hits_body(const game *g, point p)
{
    /* The tail vacates its cell on this tick unless the snake is growing,
     * so moving into the current tail square is legal. */
    int limit = g->grow > 0 ? g->length : g->length - 1;
    int i;

    for (i = 0; i < limit; i++) {
        if (cells_equal(g->body[i], p)) return 1;
    }
    return 0;
}

int game_step(game *g)
{
    point head;
    int ate;

    if (g->state != GAME_RUNNING) return 0;

    head = head_after_move(g);

    if (hits_wall(head) || hits_body(g, head)) {
        g->state = GAME_DEAD;
        return 0;
    }

    ate = (head.x == g->food.x && head.y == g->food.y);

    if (ate || g->grow > 0) {
        int i;
        if (g->length >= MAX_CELLS) {
            g->state = GAME_WON;
            return 0;
        }
        for (i = g->length; i > 0; i--) g->body[i] = g->body[i - 1];
        g->length++;
        if (g->grow > 0 && !ate) g->grow--;
    } else {
        int i;
        for (i = g->length - 1; i > 0; i--) g->body[i] = g->body[i - 1];
    }

    g->body[0] = head;

    if (ate) {
        g->score += 10;
        if (!game_place_food(g)) g->state = GAME_WON;
    }

    return g->state == GAME_RUNNING;
}