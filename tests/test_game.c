#include "game.h"

#include <stdio.h>

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        checks++;                                                            \
        if (!(cond)) {                                                       \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);           \
            failures++;                                                      \
        }                                                                    \
    } while (0)

static int food_on_body(const game *g)
{
    int i;
    for (i = 0; i < g->length; i++) {
        if (g->body[i].x == g->food.x && g->body[i].y == g->food.y) return 1;
    }
    return 0;
}

static void test_init(void)
{
    game g;

    game_init(&g, 1);

    CHECK(g.length == 3);
    CHECK(g.dir == DIR_RIGHT);
    CHECK(g.state == GAME_RUNNING);
    CHECK(g.score == 0);
    CHECK(g.grow == 0);

    /* Head in the middle, body trailing left with no gaps. */
    CHECK(g.body[0].x == BOARD_WIDTH / 2);
    CHECK(g.body[0].y == BOARD_HEIGHT / 2);
    CHECK(g.body[1].x == g.body[0].x - 1 && g.body[1].y == g.body[0].y);
    CHECK(g.body[2].x == g.body[1].x - 1 && g.body[2].y == g.body[1].y);

    CHECK(!food_on_body(&g));
    CHECK(g.food.x >= 0 && g.food.x < BOARD_WIDTH);
    CHECK(g.food.y >= 0 && g.food.y < BOARD_HEIGHT);
}

static void test_step_moves_head(void)
{
    game g;
    point old_head, old_tail;

    game_init(&g, 1);
    g.food.x = 0;
    g.food.y = 0;
    if (g.food.x == g.body[0].x && g.food.y == g.body[0].y) {
        g.food.x = BOARD_WIDTH - 1;
        g.food.y = BOARD_HEIGHT - 1;
    }

    old_head = g.body[0];
    old_tail = g.body[g.length - 1];

    CHECK(game_step(&g) == 1);
    CHECK(g.body[0].x == old_head.x + 1);
    CHECK(g.body[0].y == old_head.y);
    CHECK(g.length == 3);
    CHECK(g.score == 0);
    /* The tail cell is vacated: the body shifts forward. */
    CHECK(g.body[2].x == old_tail.x + 1);
}

static void test_eating(void)
{
    game g;
    point target;

    game_init(&g, 7);
    target.x = g.body[0].x + 1;
    target.y = g.body[0].y;
    g.food = target;

    CHECK(game_step(&g) == 1);
    CHECK(g.length == 4);
    CHECK(g.score == 10);
    CHECK(!food_on_body(&g));
    CHECK(g.food.x != g.body[0].x || g.food.y != g.body[0].y);
}

static void test_growth_without_food(void)
{
    game g;

    game_init(&g, 3);
    g.food.x = 0;
    g.food.y = 0;
    g.grow = 2;

    CHECK(game_step(&g) == 1);
    CHECK(g.length == 4);
    CHECK(g.grow == 1);
    CHECK(game_step(&g) == 1);
    CHECK(g.length == 5);
    CHECK(g.grow == 0);
}

static void test_wall_collision(void)
{
    game g;
    int guard = 0;

    game_init(&g, 5);
    g.food.x = 0;
    g.food.y = 0;

    while (g.state == GAME_RUNNING && guard++ < BOARD_WIDTH * 4) {
        game_step(&g);
    }
    CHECK(g.state == GAME_DEAD);
    CHECK(g.body[0].x == BOARD_WIDTH - 1);
}

static void test_direction_rules(void)
{
    game g;

    game_init(&g, 9);
    CHECK(g.dir == DIR_RIGHT);

    game_set_direction(&g, DIR_LEFT);       /* reversal: ignored */
    CHECK(g.dir == DIR_RIGHT);

    game_set_direction(&g, DIR_RIGHT);      /* same: no change */
    CHECK(g.dir == DIR_RIGHT);

    game_set_direction(&g, DIR_UP);         /* turned */
    CHECK(g.dir == DIR_UP);

    game_set_direction(&g, DIR_DOWN);       /* now a reversal: ignored */
    CHECK(g.dir == DIR_UP);
}

/* Build a four-cell curl so we can test self-collision precisely. */
static void make_curl(game *g)
{
    game_init(g, 11);
    g->length = 4;
    g->body[0].x = 5; g->body[0].y = 5;
    g->body[1].x = 4; g->body[1].y = 5;
    g->body[2].x = 4; g->body[2].y = 4;
    g->body[3].x = 5; g->body[3].y = 4;
    g->food.x = BOARD_WIDTH - 1;
    g->food.y = BOARD_HEIGHT - 1;
    g->grow = 0;
    g->state = GAME_RUNNING;
}

static void test_self_collision(void)
{
    game g;

    make_curl(&g);
    g.dir = DIR_LEFT;                       /* head would enter body[1] */
    CHECK(game_step(&g) == 0);
    CHECK(g.state == GAME_DEAD);
}

static void test_moving_into_tail_is_allowed(void)
{
    game g;

    make_curl(&g);
    g.dir = DIR_UP;                         /* head enters the tail square */
    CHECK(game_step(&g) == 1);
    CHECK(g.state == GAME_RUNNING);
    CHECK(g.body[0].x == 5 && g.body[0].y == 4);
}

static void test_cell_kinds(void)
{
    game g;

    game_init(&g, 13);
    g.food.x = 1;
    g.food.y = 1;

    CHECK(game_cell(&g, 1, 1) == CELL_FOOD);
    CHECK(game_cell(&g, g.body[0].x, g.body[0].y) == CELL_HEAD);
    CHECK(game_cell(&g, g.body[1].x, g.body[1].y) == CELL_BODY);
    CHECK(game_cell(&g, BOARD_WIDTH - 1, BOARD_HEIGHT - 1) == CELL_EMPTY);
    CHECK(game_cell(&g, -1, 0) == CELL_EMPTY);
}

static void test_food_never_on_body(void)
{
    unsigned seed;

    for (seed = 1; seed <= 100; seed++) {
        game g;
        int iterations = 0;

        game_init(&g, seed);
        CHECK(!food_on_body(&g));

        while (iterations++ < 40 && g.state == GAME_RUNNING) {
            game_step(&g);
            if (g.state == GAME_RUNNING) CHECK(!food_on_body(&g));
        }
    }
}

static void test_full_board_is_a_win(void)
{
    game g;
    int i = 0, x, y;

    game_init(&g, 17);
    g.length = MAX_CELLS;
    for (y = 0; y < BOARD_HEIGHT; y++) {
        for (x = 0; x < BOARD_WIDTH; x++) {
            g.body[i].x = x;
            g.body[i].y = y;
            i++;
        }
    }
    CHECK(i == MAX_CELLS);

    CHECK(game_place_food(&g) == 0);
    CHECK(g.state == GAME_WON);
    CHECK(game_cell(&g, 0, 0) == CELL_HEAD);
}

static void test_step_after_death_is_inert(void)
{
    game g;
    point head;

    game_init(&g, 19);
    g.state = GAME_DEAD;
    head = g.body[0];

    CHECK(game_step(&g) == 0);
    CHECK(g.body[0].x == head.x && g.body[0].y == head.y);
    CHECK(g.state == GAME_DEAD);
}

int main(void)
{
    test_init();
    test_step_moves_head();
    test_eating();
    test_growth_without_food();
    test_wall_collision();
    test_direction_rules();
    test_self_collision();
    test_moving_into_tail_is_allowed();
    test_cell_kinds();
    test_food_never_on_body();
    test_full_board_is_a_win();
    test_step_after_death_is_inert();

    printf("\n%d checks, %d failure(s)\n", checks, failures);
    return failures ? 1 : 0;
}