#include "input.h"

#include <stdio.h>

#ifdef _WIN32

#include <conio.h>
#include <windows.h>

/* Older Windows SDKs (and MinGW headers) ship without this constant. */
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static int started = 0;
static DWORD original_mode = 0;

void input_begin(void)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    if (out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        original_mode = mode;
        /* Turn on ANSI escape processing so the renderer can use colours. */
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    started = 1;
}

void input_end(void)
{
    HANDLE out;

    if (!started) return;
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out != INVALID_HANDLE_VALUE && original_mode) {
        SetConsoleMode(out, original_mode);
    }
    started = 0;
}

int input_poll(void)
{
    int ch;

    if (!_kbhit()) return KEY_NONE;
    ch = _getch();

    if (ch == 0 || ch == 224) {          /* extended key: read the real code */
        if (!_kbhit()) return KEY_UNKNOWN;
        ch = _getch();
        switch (ch) {
        case 72: return KEY_UP;
        case 80: return KEY_DOWN;
        case 75: return KEY_LEFT;
        case 77: return KEY_RIGHT;
        default: return KEY_UNKNOWN;
        }
    }

    switch (ch) {
    case 'w': case 'W': return KEY_UP;
    case 's': case 'S': return KEY_DOWN;
    case 'a': case 'A': return KEY_LEFT;
    case 'd': case 'D': return KEY_RIGHT;
    case 'q': case 'Q': return KEY_QUIT;
    case 27:            return KEY_QUIT;     /* ESC */
    case 'p': case 'P': return KEY_PAUSE;
    case 'r': case 'R': return KEY_RESTART;
    default:            return KEY_UNKNOWN;
    }
}

void sleep_ms(int ms)
{
    Sleep((DWORD)ms);
}

#else /* POSIX */

#include <fcntl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

static int started = 0;
static struct termios original_termios;

void input_begin(void)
{
    struct termios raw;

    if (!isatty(STDIN_FILENO)) return;

    if (tcgetattr(STDIN_FILENO, &original_termios) != 0) return;
    raw = original_termios;
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0) started = 1;
}

void input_end(void)
{
    if (!started) return;
    tcsetattr(STDIN_FILENO, TCSANOW, &original_termios);
    started = 0;
}

static int read_byte(void)
{
    unsigned char c;
    ssize_t n = read(STDIN_FILENO, &c, 1);
    return n == 1 ? (int)c : -1;
}

int input_poll(void)
{
    int ch;

    /* read() can block on some terminals, so check readability first. */
    {
        fd_set set;
        struct timeval tv;

        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);
        tv.tv_sec = 0;
        tv.tv_usec = 0;
        if (select(STDIN_FILENO + 1, &set, NULL, NULL, &tv) <= 0) return KEY_NONE;
    }

    ch = read_byte();
    if (ch < 0) return KEY_NONE;

    if (ch == 27) {                       /* ESC or escape sequence */
        int second = read_byte();
        if (second < 0) return KEY_QUIT;
        if (second == '[') {
            int third = read_byte();
            switch (third) {
            case 'A': return KEY_UP;
            case 'B': return KEY_DOWN;
            case 'C': return KEY_RIGHT;
            case 'D': return KEY_LEFT;
            default:  return KEY_UNKNOWN;
            }
        }
        return KEY_QUIT;
    }

    switch (ch) {
    case 'w': case 'W': return KEY_UP;
    case 's': case 'S': return KEY_DOWN;
    case 'a': case 'A': return KEY_LEFT;
    case 'd': case 'D': return KEY_RIGHT;
    case 'q': case 'Q': return KEY_QUIT;
    case 'p': case 'P': return KEY_PAUSE;
    case 'r': case 'R': return KEY_RESTART;
    default:            return KEY_UNKNOWN;
    }
}

void sleep_ms(int ms)
{
    usleep((useconds_t)ms * 1000);
}

#endif