/*
 * input — a tiny non-blocking keyboard layer.
 *
 * Windows uses conio; everything else uses termios in raw mode. main.c only
 * ever sees key codes, so the game itself is portable.
 */
#ifndef SNAKE_INPUT_H
#define SNAKE_INPUT_H

enum {
    KEY_NONE = 0,
    KEY_UP,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT,
    KEY_QUIT,
    KEY_PAUSE,
    KEY_RESTART,
    KEY_UNKNOWN
};

/* Put the terminal into the mode the game needs. Call before the loop. */
void input_begin(void);

/* Restore whatever input_begin changed. Safe to call twice. */
void input_end(void);

/* Next key press, or KEY_NONE when no key is waiting. Never blocks. */
int input_poll(void);

void sleep_ms(int ms);

#endif /* SNAKE_INPUT_H */