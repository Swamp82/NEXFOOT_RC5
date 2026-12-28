/* The BOSS RC-5 remote's screen, 320 x 176: a two-digit red display and one tile per footswitch.
 *
 * The includer defines R5_FILL(x, y, w, h, color) and R5_TEXT(x, y, text, length, scale, ink,
 * background). R5_TEXT paints whole cells, so text of equal length is replaced without flicker.
 * tools/preview_rc5.py draws the same code on a PC. The firmware paints from a task with a
 * very small stack: keep locals few and calls shallow. */
#ifndef MD400_RC5_VIEW_H
#define MD400_RC5_VIEW_H
#include "md400_rc5.h"

#define R5_BLACK   0x0000
#define R5_WHITE   0xffff
#define R5_GRAY    0x8410
#define R5_BLUE    0x3c98
#define R5_TILE    0x18e3
#define R5_RED     0xf8a4
#define R5_AMBER   0xfd00
#define R5_GREEN   0x3f0c
#define R5_GHOST   0x2000 /* unlit segments */
#define R5_DIGIT_X 22
#define R5_DIGIT_Y 32
#define R5_DIGIT_W 60
#define R5_DIGIT_H 94
#define R5_DIGIT_P 76 /* from one digit to the next */
#define R5_BAR     11 /* segment thickness */
#define R5_SIDE_X  182
#define R5_TILE_Y  138
#define R5_SMALL   11 /* characters of a status line or a tile's small line */

typedef struct {
    uint8_t valid, dots, red, channel, page;
    uint8_t segments[2];
    uint16_t ink;
    const char *title, *status[2];
    uint8_t value;
    uint8_t controls, column[4]; /* the control screen */
} rc5_drawn_t;

/* Horizontal segments taper at the ends, vertical ones at the top and bottom. */
static void r5_segment(uint16_t x, uint16_t y, uint8_t segment, uint16_t color)
{
    /* a b c d e f g: x, y, vertical */
    static const uint8_t at[7][3] = {
        {2, 0, 0}, {R5_DIGIT_W - R5_BAR, 2, 1}, {R5_DIGIT_W - R5_BAR, R5_DIGIT_H / 2 + 1, 1},
        {2, R5_DIGIT_H - R5_BAR, 0}, {0, R5_DIGIT_H / 2 + 1, 1}, {0, 2, 1},
        {2, (R5_DIGIT_H - R5_BAR) / 2, 0}};
    uint8_t i, in;

    x += at[segment][0];
    y += at[segment][1];
    for (i = 0; i < R5_BAR; ++i) {
        in = (uint8_t)(i < R5_BAR / 2 ? R5_BAR / 2 - i : i - R5_BAR / 2);
        if (at[segment][2]) {
            R5_FILL(x + i, y + 5 + in, 1, R5_DIGIT_H / 2 - 13 - 2 * in, color);
        } else {
            R5_FILL(x + 5 + in, y + i, R5_DIGIT_W - 14 - 2 * in, 1, color);
        }
    }
}

static void r5_digit(rc5_drawn_t *d, uint8_t which, uint8_t digit, uint16_t ink, uint8_t all)
{
    static const uint8_t shapes[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
    uint8_t now = digit < 10 ? shapes[digit] : 0, i;

    for (i = 0; i < 7; ++i) {
        /* unchanged, or dark before and after */
        if (!all && !((d->segments[which] ^ now) & (1 << i)) && (ink == d->ink || !(now & (1 << i)))) continue;
        r5_segment((uint16_t)(R5_DIGIT_X + which * R5_DIGIT_P), R5_DIGIT_Y, i, now & (1 << i) ? ink : R5_GHOST);
    }
    d->segments[which] = now;
}

static uint8_t r5_length(const char *text)
{
    uint8_t n = 0;
    while (text[n]) n++;
    return n;
}

static void r5_two(char *to, uint8_t number)
{
    to[0] = (char)('0' + number / 10);
    to[1] = (char)('0' + number % 10);
}

/* Tile texts: the large line, then the small one. */
static void r5_tile(uint8_t i, const char *big, const char *small, uint16_t color)
{
    uint16_t x = (uint16_t)(i * 80 + 2);
    uint8_t n = r5_length(big);

    R5_FILL(x, R5_TILE_Y, 76, 3, color);
    R5_FILL(x, R5_TILE_Y + 3, 76, 35, R5_TILE);
    R5_TEXT((uint16_t)(x + (76 - (n * 12 - 2)) / 2), R5_TILE_Y + 7, big, n, 2, R5_WHITE, R5_TILE);
    n = r5_length(small);
    if (n) R5_TEXT((uint16_t)(x + (76 - (n * 6 - 1)) / 2), R5_TILE_Y + 27, small, n, 1, R5_GRAY, R5_TILE);
}

/* The top bar and the frame, the same on every screen. The title is 13 characters. */
static void r5_header(rc5_drawn_t *d, const rc5_view_t *v, const char *title)
{
    static char text[6];
    static uint8_t i;

    if (!d->valid) {
        R5_FILL(0, 0, 320, 176, R5_BLACK);
        R5_FILL(0, 24, 320, 2, R5_BLUE);
        R5_FILL(0, 132, 320, 2, R5_BLUE);
    }
    if (!d->valid || d->title != title) R5_TEXT(8, 5, title, 13, 2, R5_BLUE, R5_BLACK);
    if (!d->valid || d->channel != v->s.channel) {
        memcpy(text, "CH ", 3);
        r5_two(text + 3, (uint8_t)(v->s.channel + 1));
        R5_TEXT(216, 5, text, 5, 2, R5_WHITE, R5_BLACK);
    }
    if (!d->valid || d->dots != v->dots || d->red != v->red) {
        for (i = 0; i < 3; ++i) {
            R5_FILL((uint16_t)(286 + i * 10), 8, 7, 9, i < v->dots ? (v->red ? R5_RED : R5_WHITE) : R5_BLACK);
        }
    }
    d->title = title;
    d->channel = v->s.channel;
    d->dots = v->dots;
    d->red = v->red;
}

/* One column per knob, above its switch: name, level and value. Column 1 is only the memory. */
static void r5_column(rc5_drawn_t *d, uint8_t i, uint8_t value)
{
    static const char *const names[4] = {"MEMORY", "LOOP", "RHYTHM", "BEAT"};
    static char text[7];
    static uint16_t x;
    static uint8_t n;

    x = (uint16_t)(i * 80 + 2);
    if (!d->valid) {
        n = r5_length(names[i]);
        R5_TEXT((uint16_t)(x + (76 - (n * 12 - 2)) / 2), 33, names[i], n, 2, R5_WHITE, R5_BLACK);
    }
    if (i) { /* level: 48 high, dark until the value is known */
        n = value == RC5_NONE ? 0 : i - 1 == RC5_V_PATTERN ?
            (uint8_t)((value * 48 + RC5_PATTERN_MAX - 1) / RC5_PATTERN_MAX) : (uint8_t)((value * 48 + 126) / 127);
        if (n < 48) R5_FILL(x + 24, 55, 28, 48 - n, value == RC5_NONE ? R5_TILE : R5_GHOST);
        if (n) R5_FILL(x + 24, 55 + 48 - n, 28, n, R5_RED);
    }
    memcpy(text, "  --  ", 7);
    if (value != RC5_NONE) {
        memcpy(text, "      ", 7);
        if (value > 99) text[1] = '1';
        if (value > 9) text[2] = (char)('0' + value / 10 % 10);
        text[3] = (char)('0' + value % 10);
    }
    R5_TEXT(x + 3, i ? 110 : 72, text, 6, 2, value == RC5_NONE ? R5_GRAY : R5_RED, R5_BLACK);
    d->column[i] = value;
}

static void r5_controls(rc5_drawn_t *d, const rc5_view_t *v)
{
    static uint8_t i, value;

    r5_header(d, v, v->leaving ? "KEEP HOLDING " : "CONTROLS     ");
    for (i = 0; i < 4; ++i) {
        value = i ? v->s.value[i - 1] : v->s.loaded;
        if (!d->valid || d->column[i] != value) r5_column(d, i, value);
    }
    if (!d->valid) {
        r5_tile(0, "RHYTHM", "START/STOP", R5_BLUE);
        r5_tile(1, "TAP", "TEMPO", R5_BLUE);
        r5_tile(2, "BACK", "MEMORIES", R5_BLUE);
        r5_tile(3, "PLAY", "REC/STOP", R5_BLUE);
    }
    d->valid = 1;
}

static void rc5_paint(rc5_drawn_t *d, const rc5_view_t *v)
{
    static const char *const knobs[RC5_VALUES] = {"LOOP LEVEL ", "RHYTHM LEV ", "PATTERN    "};
    static const char *const sent[4] = {"SENT       ", "CLEAR      ", "UNDO/REDO  ", "PLAY/STOP  "};
    static char amount[R5_SMALL + 1];
    static const char *status[2], *big[4], *small[4];
    static uint8_t page, number, value, i;
    static uint16_t ink;
    uint8_t all;

    i = !v->s.settings && v->s.controls;
    if (d->controls != i) d->valid = 0;
    d->controls = i;
    if (i) {
        r5_controls(d, v);
        return;
    }
    all = !d->valid;
    /* 0 ready, 1 waiting with a memory to go back to, 2 nothing sent yet, 3 settings, 4 clearing */
    page = v->s.settings ? 3 : v->s.clearing ? 4 : !rc5_waiting(&v->s) ? 0 : v->s.loaded == RC5_NONE ? 2 : 1;
    /* 100 leaves the digits dark: with nothing sent yet, the RC-5's memory is unknown */
    number = page == 3 ? (uint8_t)(v->s.channel + 1) : page == 4 && v->s.loaded == RC5_NONE ? 100 : v->s.shown;
    ink = page == 3 ? R5_BLUE : page == 4 ? R5_GREEN : page ? R5_AMBER : R5_RED;

    r5_header(d, v, "RC-5 REMOTE  ");
    r5_digit(d, 0, (uint8_t)(number / 10), ink, all);
    r5_digit(d, 1, number > 99 ? 10 : (uint8_t)(number % 10), ink, all);

    if (all || page != d->page) {
        R5_TEXT(R5_SIDE_X, 38, page == 3 ? "MIDI       " : page == 4 ? "CLEAR      " : "MEMORY     ", R5_SMALL, 2, R5_WHITE, R5_BLACK);
        R5_TEXT(R5_SIDE_X, 58, page == 3 ? "CHANNEL    " : page == 4 ? "THE LOOP   " : "A+B: MORE  ",
                R5_SMALL, 2, page > 2 ? R5_WHITE : R5_GRAY, R5_BLACK);
    }
    value = v->s.knob && page < 3 ? v->s.value[v->s.knob - 1] : RC5_NONE;
    if (value != RC5_NONE) {
        memcpy(amount, "           ", R5_SMALL + 1);
        amount[0] = value > 99 ? '1' : ' ';
        r5_two(amount + 1, value % 100);
        if (value < 10) amount[1] = ' ';
    }
    status[0] = v->leaving ? "KEEP       " : page == 3 ? "EDIT:      " : page == 4 ? "PRESS A    " :
                value != RC5_NONE ? knobs[v->s.knob - 1] : v->s.failed ? "CHANNEL    " :
                page ? "PRESS A    " : sent[v->s.sent];
    status[1] = v->leaving ? "HOLDING    " : page == 3 ? "SAVE       " : page == 4 ? "TO CLEAR   " :
                value != RC5_NONE ? amount : v->s.failed ? "NOT SAVED  " :
                page ? "TO LOAD    " : v->s.sent ? "SENT       " : "           ";
    for (i = 0; i < 2; ++i) {
        if (all || status[i] != d->status[i] || ink != d->ink || (status[i] == amount && value != d->value)) {
            R5_TEXT(R5_SIDE_X, (uint16_t)(88 + i * 20), status[i], R5_SMALL, 2, ink, R5_BLACK);
            d->status[i] = status[i];
        }
    }

    if (all || page != d->page) {
        big[0] = page == 0 ? "DOWN" : page == 3 ? "CH -" : page == 4 ? "CLEAR" : "LOAD";
        big[1] = page == 1 || page == 4 ? "BACK" : page == 3 ? "CH +" : "UP";
        big[2] = page > 2 ? "" : "UNDO";
        big[3] = "PLAY";
        small[0] = page == 0 ? "HOLD -10" : "";
        small[1] = page == 0 || page == 2 ? "HOLD +10" : "";
        small[2] = page > 2 ? "" : "HOLD CLEAR";
        small[3] = "REC/STOP";
        for (i = 0; i < 4; ++i) {
            r5_tile(i, big[i], small[i], page > 2 && i == 2 ? R5_TILE : !i ? ink : R5_BLUE);
        }
    }
    d->page = page;
    d->ink = ink;
    d->value = value;
    d->valid = 1;
}
#endif
