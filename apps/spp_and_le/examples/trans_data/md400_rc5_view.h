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
    uint8_t segments[3];
    uint16_t ink;
    const char *title, *status[2];
    uint8_t value;
    uint8_t tempo; /* the tempo page */
    uint16_t bpm;
    uint8_t setup, setup_page, setting[4]; /* the setup menu */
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
    static const uint8_t shapes[12] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f, 0x40, 0}; /* and -, dark */
    uint8_t now = shapes[digit], i;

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
    if (!d->valid || d->channel != v->s.set[RC5_S_CHANNEL]) {
        memcpy(text, "CH ", 3);
        r5_two(text + 3, (uint8_t)(v->s.set[RC5_S_CHANNEL] + 1));
        R5_TEXT(216, 5, text, 5, 2, R5_WHITE, R5_BLACK);
    }
    if (!d->valid || d->dots != v->dots || d->red != v->red) {
        for (i = 0; i < 3; ++i) {
            R5_FILL((uint16_t)(286 + i * 10), 8, 7, 9, i < v->dots ? (v->red ? R5_RED : R5_WHITE) : R5_BLACK);
        }
    }
    d->title = title;
    d->channel = v->s.set[RC5_S_CHANNEL];
    d->dots = v->dots;
    d->red = v->red;
}

/* Text in a field of a fixed width, so that nothing of a longer one stays behind. */
static __attribute__((noinline)) void r5_field(uint16_t x, uint16_t y, const char *text, uint8_t width, uint8_t scale, uint16_t ink)
{
    static char field[16];
    static uint8_t n;

    n = r5_length(text);
    memset(field, ' ', sizeof(field));
    memcpy(field, text, n);
    R5_TEXT(x, y, field, width, scale, ink, R5_BLACK);
}

/* The names of a function: large, at most 6 characters; the small line under it, at most 12; on the
 * main screen, at most 11; and as the RC-5 writes it, at most 12. */
enum { R5_SHORT, R5_MORE, R5_NAME, R5_RC5 };
static const char *r5_name(uint8_t function, uint8_t which)
{
    static const char *const names[RC5_FUNCTIONS][4] = {
        [RC5_F_OFF] = {"", "", "OFF", ""},
        [RC5_F_PLAY] = {"REC", "PLAY/STOP", "REC/PLAY", "TRK PLY/STP"},
        [RC5_F_STOP] = {"STOP", "LOOP", "STOP", ""},
        [RC5_F_CLEAR] = {"CLEAR", "LOOP", "CLEAR", "TRK CLEAR"},
        [RC5_F_UNDO] = {"UNDO", "REDO", "UNDO/REDO", "TRK UND/RED"},
        [RC5_F_TAP] = {"TAP", "TEMPO", "TAP TEMPO", "TAP TEMPO"},
        [RC5_F_RHYTHM] = {"RHYTHM", "START/STOP", "RHYTHM", "RHYTHM P/S"},
        [RC5_F_UP] = {"MEM+1", "", "MEMORY +1", ""},
        [RC5_F_DOWN] = {"MEM-1", "", "MEMORY -1", ""},
        [RC5_F_UP_10] = {"MEM+10", "", "MEMORY +10", ""},
        [RC5_F_DOWN_10] = {"MEM-10", "", "MEMORY -10", ""},
        [RC5_F_START] = {"START", "ALL", "START ALL", ""},
        [RC5_F_TRK_LEVEL1] = {"LOOP", "LEVEL", "LOOP LEVEL", "TRK LEVEL1"},
        [RC5_F_TRK_LEVEL2] = {"LOOP 2", "LEVEL", "LOOP LEV 2", "TRK LEVEL2"},
        [RC5_F_RHY_LEVEL1] = {"RHYTHM", "LEVEL", "RHYTHM LEV", "RHYTHM LEV1"},
        [RC5_F_RHY_LEVEL2] = {"RHY 2", "LEVEL", "RHYTHM LEV2", "RHYTHM LEV2"},
        [RC5_F_MEM_LEVEL1] = {"MEMORY", "LEVEL", "MEMORY LEV", "MEMORY LEV1"},
        [RC5_F_MEM_LEVEL2] = {"MEM 2", "LEVEL", "MEMORY LEV2", "MEMORY LEV2"},
        [RC5_F_PATTERN] = {"BEAT", "PATTERN", "PATTERN", "PATTERN"},
        [RC5_F_KIT] = {"KIT", "DRUMS", "DRUM KIT", "KIT"},
        [RC5_F_REVERB] = {"REVERB", "RHYTHM", "REVERB", "REVERB"},
        [RC5_F_TONE_LOW] = {"LOW", "TONE", "TONE LOW", "TONE LOW"},
        [RC5_F_TONE_HIGH] = {"HIGH", "TONE", "TONE HIGH", "TONE HIGH"},
        [RC5_F_FADE_TIME] = {"FADE", "TIME", "FADE TIME", "FADE TIME"},
        [RC5_F_REVERSE] = {"REVERS", "LOOP", "REVERSE", "TRK REVERSE"},
        [RC5_F_1SHOT] = {"1SHOT", "LOOP", "1SHOT", "TRK 1SHOT"},
        [RC5_F_RHY_PLAY] = {"R.PLAY", "RHYTHM", "RHYTHM PLAY", "RHYTHM PLAY"},
        [RC5_F_RHY_STOP] = {"R.STOP", "RHYTHM", "RHYTHM STOP", "RHYTHM STOP"},
        [RC5_F_TEMPO_UP] = {"TEMPO+", "FASTER", "TEMPO UP", "TEMPO UP"},
        [RC5_F_TEMPO_DOWN] = {"TEMPO-", "SLOWER", "TEMPO DOWN", "TEMPO DOWN"},
        [RC5_F_FILL] = {"FILL", "ON/OFF", "FILL", "RHY FILL"},
        [RC5_F_VARIATION] = {"VARI", "A/B", "VARIATION", "VARIATION"},
        [RC5_F_PART1] = {"PART 1", "ON/OFF", "PART 1", "RHY PART1"},
        [RC5_F_PART2] = {"PART 2", "ON/OFF", "PART 2", "RHY PART2"},
        [RC5_F_PART3] = {"PART 3", "ON/OFF", "PART 3", "RHY PART3"},
        [RC5_F_PART4] = {"PART 4", "ON/OFF", "PART 4", "RHY PART4"},
        [RC5_F_VAR_CHANGE] = {"VAR.CH", "WHEN", "VAR.CHANGE", "VAR.CHANGE"},
        [RC5_F_REC_ACTION] = {"REC.AC", "THEN", "REC ACTION", "REC ACTION"},
        [RC5_F_DUB_MODE] = {"DUB", "MODE", "DUB MODE", "DUB MODE"},
        [RC5_F_AUTO_REC] = {"AUTO", "REC", "AUTO REC", "AUTO REC"},
        [RC5_F_TRK_START] = {"T.STRT", "LOOP: HOW", "TRK START", "TRK START"},
        [RC5_F_TRK_STOP] = {"T.STOP", "LOOP: HOW", "TRK STOP", "TRK STOP"},
        [RC5_F_RHY_START] = {"R.STRT", "RHYTHM: WHEN", "RHY START", "RHY START"},
        [RC5_F_RHY_END] = {"R.END", "RHYTHM: WHEN", "RHY STOP", "RHY STOP"},
        [RC5_F_REC_COUNT] = {"REC.CT", "COUNT-IN", "REC COUNT", "REC COUNT"},
        [RC5_F_PLAY_COUNT] = {"PLY.CT", "COUNT-IN", "PLAY COUNT", "PLAY COUNT"},
        [RC5_F_MEM_INC] = {"M.INC", "RC-5 MEMORY", "MEMORY INC", "MEMORY INC"},
        [RC5_F_MEM_DEC] = {"M.DEC", "RC-5 MEMORY", "MEMORY DEC", "MEMORY DEC"}};
    return names[function][which];
}

/* The options of a choice, in the order of the RC-5's manual, at most 11 characters */
static const char *r5_option(uint8_t function, uint8_t value)
{
    static const char *const standard[2] = {"OFF", "ON"};
    static const char *const kits[7] = {"STUDIO", "ROCK", "JAZZ", "BRUSH", "CAJON", "R&B", "808+909"};
    static const char *const others[RC5_FUNCTIONS - RC5_F_VARIATION][3] = {
#define R5_AT(f) [RC5_F_##f - RC5_F_VARIATION]
        R5_AT(VARIATION) = {"A", "B"}, R5_AT(VAR_CHANGE) = {"MEASURE", "LOOP END"},
        R5_AT(REC_ACTION) = {"TO OVERDUB", "TO PLAY"}, R5_AT(DUB_MODE) = {"OVERDUB", "REPLACE"},
        R5_AT(TRK_START) = {"IMMEDIATE", "FADE IN"}, R5_AT(TRK_STOP) = {"IMMEDIATE", "FADE OUT", "LOOP END"},
        R5_AT(RHY_START) = {"LOOP START", "REC END", "BEFORE LOOP"}, R5_AT(RHY_END) = {"OFF", "LOOP STOP", "REC END"},
        R5_AT(REC_COUNT) = {"OFF", "1 MEASURE"}, R5_AT(PLAY_COUNT) = {"OFF", "1 MEASURE"}};
#undef R5_AT
    if (value > rc5_kind(function)->top) return "SENT";
    if (function == RC5_F_KIT) return kits[value];
    if (function >= RC5_F_VARIATION && others[function - RC5_F_VARIATION][0]) return others[function - RC5_F_VARIATION][value];
    return standard[value];
}

/* One setting: its value, large, and what it means, small. The column is the knob's. */
static __attribute__((noinline)) void r5_setting(uint8_t column, uint8_t item, uint8_t value, uint8_t ready)
{
    static char text[4];
    static const char *big, *small;
    static uint16_t x;
    static uint8_t n, dim;

    dim = 0;
    if (item == RC5_S_PAIR || item == RC5_S_CHANNEL) {
        n = item == RC5_S_PAIR ? value : (uint8_t)(value + 1);
        r5_two(text, n);
        text[2] = item == RC5_S_PAIR ? '0' : 0;
        text[3] = 0;
        big = item == RC5_S_PAIR && n < 10 ? text + 1 : text;
        small = item == RC5_S_PAIR ? "MS" : "CHANNEL";
    } else {
        dim = !value || !ready;
        big = value ? r5_name(value, R5_SHORT) : "OFF";
        small = !ready ? "NO CC" : item >= RC5_S_CC ? r5_name(value, R5_RC5) :
                value == RC5_F_TAP && item < RC5_S_AB && (item & 1) ? "SHOWS BPM" : r5_name(value, R5_MORE);
    }
    x = (uint16_t)(column * 80 + 2);
    R5_FILL(x, 58, 76, 46, R5_TILE);
    n = r5_length(big);
    R5_TEXT((uint16_t)(x + (76 - (n * 12 - 2)) / 2), 67, big, n, 2, dim ? R5_GRAY : R5_AMBER, R5_TILE);
    n = r5_length(small);
    if (n) R5_TEXT((uint16_t)(x + (76 - (n * 6 - 1)) / 2), 89, small, n, 1, R5_WHITE, R5_TILE);
}

static __attribute__((noinline)) void r5_setup(rc5_drawn_t *d, const rc5_view_t *v)
{
    static const char *const titles[RC5_PAGES] = {"SETUP: PRESS ", "SETUP: HOLD  ", "SETUP: PAIRS ", "SETUP: KNOBS ",
        "SETUP: CC 80 ", "SETUP: CC 84 "};
    static const char *const heads[RC5_PAGES][4] = {{"A", "B", "C", "D"}, {"HOLD A", "HOLD B", "HOLD C", "HOLD D"},
        {"A+B", "C+D", "PAIR", "MIDI"}, {"PEDAL", "KNOB 2", "KNOB 3", "KNOB 4"},
        {"CC 80", "CC 81", "CC 82", "CC 83"}, {"CC 84", "CC 85", "CC 86", "CC 87"}};
    static const char *const pages[RC5_PAGES] = {"PRESS", "HOLD", "PAIRS", "KNOBS", "CC 80", "CC 84"};
    static const char *const about[RC5_PAGES] = {"A B C D", "A B C D", "TIME, MIDI", "AGAIN: CC 80", "AGAIN: CC 84", "AGAIN: KNOBS"};
    static uint8_t i, n, page, value;

    page = v->s.page;
    if (d->setup_page != page) d->valid = 0;
    r5_header(d, v, v->leaving ? "KEEP HOLDING " : titles[page]);
    for (i = 0; i < 4; ++i) {
        value = v->s.set[rc5_setting(page, i)];
        if (d->valid && d->setting[i] == value) continue;
        r5_setting(i, rc5_setting(page, i), value, rc5_setting(page, i) == RC5_S_PAIR || rc5_setting(page, i) == RC5_S_CHANNEL ||
                   rc5_ready(&v->s, value));
        d->setting[i] = value;
    }
    if (!d->valid) {
        for (i = 0; i < 4; ++i) {
            n = r5_length(heads[page][i]);
            R5_TEXT((uint16_t)(i * 80 + 2 + (76 - (n * 12 - 2)) / 2), 36, heads[page][i], n, 2, R5_WHITE, R5_BLACK);
            n = i == RC5_D && page > RC5_PAGE_KNOBS ? page : i; /* the page this switch is on */
            r5_tile(i, pages[n], page < RC5_PAGE_KNOBS && i == RC5_D ? "PEDAL AND CC" : about[n], n == page ? R5_AMBER : R5_BLUE);
        }
        R5_TEXT(8, 114, page > RC5_PAGE_KNOBS ? "CHOOSE THE SAME ON THE RC-5     " : "TURN A KNOB TO CHANGE ITS COLUMN", 32, 1,
                R5_GRAY, R5_BLACK);
        R5_TEXT(254, 114, "EDIT: SAVE", 10, 1, R5_WHITE, R5_BLACK);
    }
    d->setup_page = page;
    d->valid = 1;
}

/* A switch with its own functions */
static __attribute__((noinline)) void r5_assigned(uint8_t i, const rc5_view_t *v)
{
    static char text[13];
    static uint8_t press, hold;
    static const char *name;

    press = v->s.set[2 * i + RC5_S_PRESS];
    hold = v->s.set[2 * i + RC5_S_HOLD];
    name = rc5_ready(&v->s, hold) ? r5_name(hold, R5_SHORT) : "NO CC";
    memcpy(text, "HOLD ", 5);
    memcpy(text + 5, name, (size_t)r5_length(name) + 1);
    r5_tile(i, r5_name(press, R5_SHORT), !rc5_ready(&v->s, press) ? "NO CC" : hold ? text : r5_name(press, R5_MORE),
            press || hold ? R5_BLUE : R5_TILE);
}

/* Three digits: the tempo as tapped, or dashes. */
static __attribute__((noinline)) void r5_tempo(rc5_drawn_t *d, const rc5_view_t *v)
{
    static const char *const switches[RC5_SWITCHES] = {"TAP A", "TAP B", "TAP C", "TAP D"};
    static uint8_t i, own, all, digit;
    static uint16_t bpm;

    own = v->s.tempo - 1;
    bpm = v->s.bpm;
    all = !d->valid;
    r5_header(d, v, v->leaving ? "KEEP HOLDING " : "TAP TEMPO    ");
    if (all || bpm != d->bpm) {
        for (i = 0; i < 3; ++i) {
            digit = (uint8_t)(i == 0 ? bpm / 100 : i == 1 ? bpm / 10 % 10 : bpm % 10);
            if (!bpm) digit = 10;
            else if (!i && !digit) digit = 11;
            r5_digit(d, i, digit, R5_RED, all);
        }
    }
    if (all) {
        R5_TEXT(250, 32, "BPM", 3, 2, R5_WHITE, R5_BLACK);
        R5_TEXT(250, 113, switches[own], 5, 2, R5_AMBER, R5_BLACK);
        for (i = 0; i < RC5_SWITCHES; ++i) {
            if (i == own) r5_tile(i, "TAP", "TEMPO", R5_AMBER);
            else if (i == (own ^ 1)) r5_tile(i, "BACK", "", R5_BLUE);
            else r5_assigned(i, v);
        }
    }
    d->bpm = bpm;
    d->ink = R5_RED;
    d->valid = 1;
}

static __attribute__((noinline)) void r5_pair(uint16_t y, const char *switches, uint8_t function)
{
    static char text[12];

    if (function) {
        memcpy(text, switches, 4);
        memcpy(text + 4, r5_name(function, R5_SHORT), (size_t)r5_length(r5_name(function, R5_SHORT)) + 1);
    }
    r5_field(R5_SIDE_X, y, function ? text : "", R5_SMALL, 2, R5_GRAY);
}

static void rc5_paint(rc5_drawn_t *d, const rc5_view_t *v)
{
    static char amount[4];
    static const char *status[2];
    static uint8_t page, value, i, all, sent, none;
    static uint16_t ink;

    if (d->setup != v->s.setup || d->tempo != v->s.tempo) d->valid = 0;
    d->setup = v->s.setup;
    d->tempo = v->s.tempo;
    if (v->s.setup) {
        r5_setup(d, v);
        return;
    }
    if (v->s.tempo) {
        r5_tempo(d, v);
        return;
    }
    all = !d->valid;
    /* 0 ready, 1 choosing a memory, 2 clearing */
    page = v->s.clearing ? 2 : v->s.browsing ? 1 : 0;
    ink = page == 2 ? R5_GREEN : page ? R5_AMBER : R5_RED;

    r5_header(d, v, "RC-5 REMOTE  ");
    /* two dashes: with nothing sent yet, the RC-5's memory is unknown */
    i = v->s.loaded == RC5_NONE && page != 1;
    r5_digit(d, 0, i ? 10 : (uint8_t)(v->s.shown / 10), ink, all);
    r5_digit(d, 1, i ? 10 : (uint8_t)(v->s.shown % 10), ink, all);

    if (all || page != d->page) {
        r5_field(R5_SIDE_X, 32, page == 2 ? "CLEAR" : "MEMORY", R5_SMALL, 2, R5_WHITE);
        if (page == 2) {
            r5_field(R5_SIDE_X, 51, "THE LOOP?", R5_SMALL, 2, R5_WHITE);
            r5_field(R5_SIDE_X, 70, "", R5_SMALL, 2, R5_WHITE);
        } else {
            r5_pair(51, "A+B ", v->s.set[RC5_S_AB]);
            r5_pair(70, "C+D ", v->s.set[RC5_S_CD]);
        }
    }
    value = v->s.knob && !page ? v->s.value[v->s.knob] : RC5_NONE;
    none = v->s.knob && !page && !rc5_ready(&v->s, v->s.knob); /* a knob without a controller */
    sent = v->s.sent;
    if (value != RC5_NONE) {
        amount[0] = value > 99 ? '1' : ' ';
        r5_two(amount + 1, value % 100);
        if (value < 10) amount[1] = ' ';
        amount[3] = 0;
    }
    status[0] = v->leaving ? "KEEP" : page ? "PRESS A" : none || value != RC5_NONE ? r5_name(v->s.knob, R5_NAME) :
                v->s.failed ? "SETUP" : sent == RC5_F_OFF ? "READY" : sent == RC5_F_UP ? "SENT" : r5_name(sent, R5_NAME);
    status[1] = v->leaving ? "HOLDING" : page == 2 ? "TO CLEAR" : page ? "TO LOAD" : none ? "NO CC" :
                value != RC5_NONE ? amount : v->s.failed ? "NOT SAVED" : sent == RC5_F_OFF || sent == RC5_F_UP ? "" :
                !rc5_ready(&v->s, sent) ? "NO CC" :
                rc5_kind(sent)->kind == RC5_CHOICE && v->s.value[sent] != RC5_NONE ? r5_option(sent, v->s.value[sent]) : "SENT";
    for (i = 0; i < 2; ++i) {
        if (all || status[i] != d->status[i] || ink != d->ink || (status[i] == amount && value != d->value)) {
            r5_field(R5_SIDE_X, (uint16_t)(94 + i * 19), status[i], R5_SMALL, 2, ink);
            d->status[i] = status[i];
        }
    }

    if (all || page != d->page) {
        for (i = 0; i < RC5_SWITCHES; ++i) {
            if (page && i == RC5_A) r5_tile(i, page == 2 ? "CLEAR" : "LOAD", "", ink);
            else if (page && i == RC5_B) r5_tile(i, "BACK", "", R5_BLUE);
            else if (page == 2) r5_tile(i, "", "", R5_TILE);
            else r5_assigned(i, v);
        }
    }
    d->page = page;
    d->ink = ink;
    d->value = value;
    d->valid = 1;
}
#endif
