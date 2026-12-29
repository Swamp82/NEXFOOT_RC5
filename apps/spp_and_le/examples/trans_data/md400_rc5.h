/* BOSS RC-5 remote: the behaviour, with no hardware in it. tests/test_rc5.c runs it on a PC.
 *
 * Program Change numbers 1-99 choose memories 1-99; as every MIDI program number, they are sent
 * as 0-98. STOP and START ALL are the MIDI Stop and Start messages. Everything else goes through
 * the RC-5's CC#80 to CC#87, which do nothing until they are assigned once in its SETUP > CONTROL
 * menu. The assignments expected here:
 *   80 TRK PLY/STP   81 TRK CLEAR    82 TRK UND/RED   83 RHYTHM P/S
 *   84 TAP TEMPO     85 TRK LEVEL1   86 RHYTHM LEV1   87 PATTERN
 * The RC-5 has no overdub function for a CC. Its TRK STOP is not used: that chooses how a loop
 * stops. The pedal shows what it last sent, not what the RC-5 confirms. */
#ifndef MD400_RC5_H
#define MD400_RC5_H
#include <stdint.h>

#define RC5_MEMORIES    99
#define RC5_NONE        0xff
#define RC5_HOLD_MS     900
#define RC5_BROWSE_MS   8000  /* a memory that was dialled but not loaded is dropped after this */
#define RC5_CLEAR_MS    10000 /* the clear question closes by itself, so a later step on A can't clear */
#define RC5_TEMPO_MS    5000  /* the tempo page closes this long after the last tap */
#define RC5_BEAT_MS     1600  /* a longer pause starts a new count; 40 BPM is 1500 */
#define RC5_KNOB_MS     1500  /* how long a knob's value stays on the screen */
#define RC5_PATTERN_MAX 74    /* the last one, Blank, in Roland's table for the RC-5 */

/* Controllers. The first five are switches: a press and a release. */
#define RC5_CC_PLAY     80
#define RC5_CC_CLEAR    81
#define RC5_CC_UNDO     82
#define RC5_CC_RHYTHM   83
#define RC5_CC_TAP      84
#define RC5_CC_LEVELS   85    /* loop level, rhythm level, pattern: 85, 86, 87 */

/* What to send: 0 for nothing. */
#define RC5_PC(memory)  ((uint16_t)(0x0100 | (memory)))
#define RC5_REALTIME(b) ((uint16_t)(0x0200 | (b)))
#define RC5_CC(c, v)    ((uint16_t)(0x8000 | (c) << 8 | (v)))
#define RC5_SWITCH(c)   RC5_CC(c, 127)
#define RC5_START       RC5_REALTIME(0xFA)
#define RC5_STOP        RC5_REALTIME(0xFC)

enum { RC5_A, RC5_B, RC5_C, RC5_D, RC5_SWITCHES }; /* footswitches */

/* What a switch can do. The numbers are stored on the pedal: only add at the end. */
enum { RC5_F_OFF, RC5_F_PLAY, RC5_F_STOP, RC5_F_CLEAR, RC5_F_UNDO, RC5_F_TAP, RC5_F_RHYTHM,
       RC5_F_UP, RC5_F_DOWN, RC5_F_UP_10, RC5_F_DOWN_10, RC5_F_START, RC5_FUNCTIONS };
/* places in value[]; a knob's or pedal's setting is this + 1, or 0 for off */
enum { RC5_V_LOOP, RC5_V_RHYTHM, RC5_V_PATTERN, RC5_VALUES };

/* The settings: places in set[]. The order is stored on the pedal. */
enum { RC5_S_PRESS, RC5_S_HOLD, /* of A, then B, C and D */
       RC5_S_AB = 2 * RC5_SWITCHES, RC5_S_CD, RC5_S_KNOB_2, RC5_S_KNOB_3, RC5_S_KNOB_4, RC5_S_PEDAL,
       RC5_S_PAIR, /* how long to wait for the second switch of a pair, in 10 ms */
       RC5_S_CHANNEL, RC5_SETTINGS };

/* The setup menu: switches A-D choose a page, and each knob changes its own column. */
enum { RC5_PAGE_PRESS, RC5_PAGE_HOLD, RC5_PAGE_PAIRS, RC5_PAGE_KNOBS, RC5_PAGES };

/* A switch on its way */
enum { RC5_IDLE, RC5_PAIRING, RC5_HOLDING, RC5_UNDECIDED, RC5_FINISHED };

typedef struct {
    uint8_t set[RC5_SETTINGS];
    uint8_t loaded;   /* last memory sent, 1-99, or RC5_NONE */
    uint8_t shown;    /* on the screen: differs from loaded while browsing */
    uint8_t browsing; /* a memory was dialled: A loads it, B goes back */
    uint8_t setup;    /* the setup menu is open */
    uint8_t page;     /* its page */
    uint8_t failed;   /* the setup could not be stored */
    uint8_t clearing; /* asking whether to clear the loop */
    uint8_t tempo;    /* the tempo page is open: the switch that taps, + 1 */
    uint8_t beats;    /* how many beats are in the average, or RC5_NONE before the first tap */
    uint16_t beat;    /* their average length in 1/16 ms */
    uint16_t bpm;     /* as tapped, 40-300, or 0: the RC-5's own is unknown */
    uint32_t tapped;  /* when, in ms */
    uint8_t sent;     /* the function sent last, RC5_F_UP for any memory, or RC5_F_OFF */
    uint8_t knob;     /* value on the screen: its place in value[] + 1, 0 none */
    uint8_t value[RC5_VALUES]; /* as last sent, or RC5_NONE: the RC-5 has its own */
    uint8_t phase[RC5_SWITCHES];
    uint32_t down[RC5_SWITCHES]; /* when each switch was pressed, in ms */
    uint32_t turned;  /* when knob 1 last moved or the clear question opened */
    uint32_t moved;   /* the same for the other knobs and the pedal */
} rc5_t;

/* The bytes on the wire: one or two messages of *size bytes. Returns how many. */
static inline uint8_t rc5_midi(uint16_t message, uint8_t channel, uint8_t midi[2][3], uint8_t *size)
{
    uint8_t control = (message >> 8) & 0x7f;

    if (!message) return 0;
    if (!(message & 0x8000)) {
        *size = message & 0x0200 ? 1 : 2;
        midi[0][0] = message & 0x0200 ? (uint8_t)message : 0xC0 | channel;
        midi[0][1] = (uint8_t)((message & 0x7f) - 1);
        return 1;
    }
    midi[0][0] = midi[1][0] = 0xB0 | channel;
    midi[0][1] = midi[1][1] = control;
    midi[0][2] = message & 0x7f;
    midi[1][2] = 0; /* the release; right away, because holding has other functions on the RC-5 */
    *size = 3;
    return control < RC5_CC_LEVELS ? 2 : 1;
}

static inline uint8_t rc5_lowest(uint8_t item)
{
    return item == RC5_S_PAIR ? 3 : 0;
}

static inline uint8_t rc5_highest(uint8_t item)
{
    return item < RC5_S_KNOB_2 ? RC5_FUNCTIONS - 1 : item < RC5_S_PEDAL ? RC5_VALUES :
           item == RC5_S_PEDAL ? RC5_V_RHYTHM + 1 : 15; /* the pair time, 150 ms, and the channel */
}

/* Is this stored setup usable? */
static inline uint8_t rc5_valid(const uint8_t *set)
{
    uint8_t i;
    for (i = 0; i < RC5_SETTINGS; ++i) {
        if (set[i] < rc5_lowest(i) || set[i] > rc5_highest(i)) return 0;
    }
    return 1;
}

static inline void rc5_forget(rc5_t *s)
{
    uint8_t i;
    for (i = 0; i < RC5_VALUES; ++i) s->value[i] = RC5_NONE;
    s->knob = 0;
    s->bpm = 0;
    s->beats = RC5_NONE;
}

static inline void rc5_init(rc5_t *s)
{
    static const uint8_t standard[RC5_SETTINGS] = {
        RC5_F_PLAY, RC5_F_OFF, RC5_F_STOP, RC5_F_CLEAR, RC5_F_TAP, RC5_F_RHYTHM, RC5_F_UNDO, RC5_F_OFF,
        RC5_F_UP, RC5_F_DOWN, RC5_V_LOOP + 1, RC5_V_RHYTHM + 1, RC5_V_PATTERN + 1, RC5_V_LOOP + 1, 6, 0};
    uint8_t i;

    for (i = 0; i < RC5_SETTINGS; ++i) s->set[i] = standard[i];
    for (i = 0; i < RC5_SWITCHES; ++i) {
        s->phase[i] = RC5_IDLE;
        s->down[i] = 0;
    }
    rc5_forget(s);
    s->loaded = RC5_NONE;
    s->shown = 1;
    s->browsing = s->setup = s->page = s->failed = s->clearing = s->tempo = 0;
    s->sent = RC5_F_OFF;
    s->turned = s->moved = s->tapped = 0;
    s->beat = 0;
}

static inline uint8_t rc5_wrap(uint8_t memory, int by)
{
    int to = ((int)memory - 1 + by) % RC5_MEMORIES;
    return (uint8_t)((to < 0 ? to + RC5_MEMORIES : to) + 1);
}

static inline void rc5_stop_browsing(rc5_t *s)
{
    s->browsing = 0;
    s->shown = s->loaded == RC5_NONE ? 1 : s->loaded;
}

/* Switches that are down now do nothing more: the page under them has changed. */
static inline void rc5_finish(rc5_t *s)
{
    uint8_t i;
    for (i = 0; i < RC5_SWITCHES; ++i) if (s->phase[i] != RC5_IDLE) s->phase[i] = RC5_FINISHED;
}

static inline uint16_t rc5_load(rc5_t *s, uint8_t memory)
{
    rc5_forget(s); /* the memory brings its own settings */
    s->browsing = s->failed = 0;
    s->sent = RC5_F_UP;
    s->loaded = s->shown = memory;
    return RC5_PC(memory);
}

/* From the memory that was sent last. The first step loads memory 1. */
static inline uint16_t rc5_step(rc5_t *s, int by)
{
    return rc5_load(s, s->loaded == RC5_NONE ? 1 : rc5_wrap(s->loaded, by));
}

/* Tap the tempo and work out the BPM: the average of the last beats, up to 8. After a pause, or
 * when a beat is a quarter longer or shorter than the average, the count starts again. */
static inline uint16_t rc5_tap(rc5_t *s, uint32_t now)
{
    uint32_t beat = (uint32_t)(now - s->tapped), off;

    s->sent = RC5_F_TAP;
    s->tapped = now;
    if (s->beats == RC5_NONE || beat > RC5_BEAT_MS) {
        s->beats = 0;
        return RC5_SWITCH(RC5_CC_TAP);
    }
    beat = 16 * (beat < 100 ? 100 : beat);
    off = beat > s->beat ? beat - s->beat : s->beat - beat;
    if (4 * off > s->beat) s->beats = 0;
    s->beat = (uint16_t)((s->beat * (uint32_t)s->beats + beat) / (s->beats + 1u));
    if (s->beats < 7) s->beats++;
    beat = (16 * 60000u + s->beat / 2) / s->beat;
    s->bpm = (uint16_t)(beat < 40 ? 40 : beat > 300 ? 300 : beat);
    return RC5_SWITCH(RC5_CC_TAP);
}

/* The tempo page, for a switch that has TAP TEMPO as its hold function. Sends nothing yet. */
static inline void rc5_open_tempo(rc5_t *s, uint8_t i, uint32_t now)
{
    rc5_stop_browsing(s);
    rc5_finish(s);
    s->knob = s->failed = 0;
    s->beats = RC5_NONE;
    s->tempo = i + 1;
    s->turned = now;
}

/* Carry out a function. Returns what to send. */
static inline uint16_t rc5_run(rc5_t *s, uint8_t function, uint32_t now)
{
    static const uint8_t cc[RC5_FUNCTIONS] = {[RC5_F_PLAY] = RC5_CC_PLAY, [RC5_F_UNDO] = RC5_CC_UNDO,
                                              [RC5_F_RHYTHM] = RC5_CC_RHYTHM};
    switch (function) {
    case RC5_F_OFF:
        return 0;
    case RC5_F_UP:
        return rc5_step(s, 1);
    case RC5_F_DOWN:
        return rc5_step(s, -1);
    case RC5_F_UP_10:
        return rc5_step(s, 10);
    case RC5_F_DOWN_10:
        return rc5_step(s, -10);
    case RC5_F_CLEAR: /* only a question */
        rc5_stop_browsing(s);
        rc5_finish(s);
        s->knob = s->failed = 0;
        s->clearing = 1;
        s->turned = now;
        return 0;
    case RC5_F_TAP:
        s->knob = s->failed = 0;
        return rc5_tap(s, now);
    default:
        s->knob = s->failed = 0;
        s->sent = function;
        return function == RC5_F_STOP ? RC5_STOP : function == RC5_F_START ? RC5_START : RC5_SWITCH(cc[function]);
    }
}

/* These always act on the press, because timing matters. With one of the others, a switch that
 * also has a hold function waits for the release, so that a hold does not do both. */
static inline uint8_t rc5_urgent(uint8_t function)
{
    return function == RC5_F_PLAY || function == RC5_F_STOP || function == RC5_F_START ||
           function == RC5_F_TAP || function == RC5_F_RHYTHM;
}

/* It is not a pair. */
static inline uint16_t rc5_single(rc5_t *s, uint8_t i, uint32_t now)
{
    uint8_t press = s->set[2 * i + RC5_S_PRESS], hold = s->set[2 * i + RC5_S_HOLD];

    if (hold != RC5_F_OFF && !rc5_urgent(press)) {
        s->phase[i] = RC5_UNDECIDED;
        return 0;
    }
    s->phase[i] = hold == RC5_F_OFF ? RC5_FINISHED : RC5_HOLDING;
    return rc5_run(s, press, now);
}

/* The setting in a column, 0-3, of a page. Knobs 2-4 are in their own columns. */
static inline uint8_t rc5_setting(uint8_t page, uint8_t column)
{
    static const uint8_t other[2][4] = {{RC5_S_AB, RC5_S_CD, RC5_S_PAIR, RC5_S_CHANNEL},
                                        {RC5_S_PEDAL, RC5_S_KNOB_2, RC5_S_KNOB_3, RC5_S_KNOB_4}};
    return page < RC5_PAGE_PAIRS ? (uint8_t)(2 * column + page) : other[page - RC5_PAGE_PAIRS][column];
}

static inline void rc5_setup_turn(rc5_t *s, uint8_t column, int by)
{
    uint8_t item = rc5_setting(s->page, column);
    int to = s->set[item] + (by > 0 ? 1 : -1);
    if (to >= rc5_lowest(item) && to <= rc5_highest(item)) s->set[item] = (uint8_t)to;
}

static inline void rc5_open_setup(rc5_t *s)
{
    rc5_stop_browsing(s);
    rc5_finish(s);
    s->knob = s->failed = 0;
    s->tempo = 0;
    s->page = RC5_PAGE_PRESS;
    s->setup = 1;
}

/* A switch went down. Returns what to send. */
static inline uint16_t rc5_down(rc5_t *s, uint8_t i, uint32_t now)
{
    uint8_t pair;

    if (i >= RC5_SWITCHES) return 0;
    s->phase[i] = RC5_FINISHED;
    s->down[i] = now;
    if (s->setup) {
        s->page = i;
        return 0;
    }
    if (s->clearing) {
        if (i > RC5_B) return 0;
        s->clearing = 0;
        if (i == RC5_B) return 0;
        s->sent = RC5_F_CLEAR;
        return RC5_SWITCH(RC5_CC_CLEAR);
    }
    if (s->browsing && i < RC5_C) {
        if (i == RC5_A) return rc5_load(s, s->shown);
        rc5_stop_browsing(s);
        return 0;
    }
    if (s->tempo) { /* its own switch taps, at once; the one beside it only goes back */
        if (i == s->tempo - 1) {
            s->turned = now;
            return rc5_tap(s, now);
        }
        pair = i == ((s->tempo - 1) ^ 1);
        s->tempo = 0;
        if (pair) return 0;
    }
    pair = s->set[i < RC5_C ? RC5_S_AB : RC5_S_CD];
    if (pair == RC5_F_OFF) return rc5_single(s, i, now);
    if (s->phase[i ^ 1] == RC5_PAIRING) {
        s->phase[i ^ 1] = RC5_FINISHED;
        return rc5_run(s, pair, now);
    }
    s->phase[i] = RC5_PAIRING;
    return 0;
}

/* A switch came up. Returns what to send. */
static inline uint16_t rc5_up(rc5_t *s, uint8_t i, uint32_t now)
{
    uint8_t phase;

    if (i >= RC5_SWITCHES) return 0;
    phase = s->phase[i];
    s->phase[i] = RC5_IDLE;
    return phase == RC5_PAIRING || phase == RC5_UNDECIDED ? rc5_run(s, s->set[2 * i + RC5_S_PRESS], now) : 0;
}

/* While a switch is down, call this often, until it returns 0. */
static inline uint16_t rc5_wait(rc5_t *s, uint32_t now)
{
    uint8_t i;
    uint16_t message;

    for (i = 0; i < RC5_SWITCHES; ++i) {
        message = 0;
        if (s->phase[i] == RC5_PAIRING) {
            if ((uint32_t)(now - s->down[i]) >= 10u * s->set[RC5_S_PAIR]) message = rc5_single(s, i, now);
        } else if ((s->phase[i] == RC5_HOLDING || s->phase[i] == RC5_UNDECIDED) &&
                   (uint32_t)(now - s->down[i]) >= RC5_HOLD_MS) {
            s->phase[i] = RC5_FINISHED;
            if (s->set[2 * i + RC5_S_HOLD] == RC5_F_TAP) rc5_open_tempo(s, i, now);
            else message = rc5_run(s, s->set[2 * i + RC5_S_HOLD], now);
        }
        if (message) return message;
    }
    return 0;
}

static inline uint16_t rc5_value(rc5_t *s, uint8_t which, uint8_t value, uint32_t now)
{
    s->knob = which + 1;
    s->moved = now;
    s->failed = 0;
    if (s->value[which] == value) return 0; /* at the end */
    s->value[which] = value;
    return RC5_CC(RC5_CC_LEVELS + which, value);
}

/* Knobs 1-4. Knob 1 only changes the screen; switch A then loads. The real values are unknown
 * until they are sent once, so the levels start in the middle, which is the RC-5's default of
 * 100 out of 200, and the pattern at the first. */
static inline uint16_t rc5_turn(rc5_t *s, uint8_t knob, int by, uint32_t now)
{
    uint8_t which, high = 127;
    int to;

    if (knob < 1 || knob > 4 || s->clearing) return 0;
    if (s->setup) {
        rc5_setup_turn(s, knob - 1, by);
        return 0;
    }
    s->tempo = 0;
    if (knob == 1) {
        if (s->loaded == RC5_NONE && !s->browsing) by = 0; /* start at memory 1 */
        s->shown = rc5_wrap(s->shown, by);
        s->browsing = s->shown != s->loaded;
        s->turned = now;
        s->failed = s->knob = 0;
        return 0;
    }
    which = s->set[RC5_S_KNOB_2 + knob - 2];
    if (!which--) return 0;
    if (which == RC5_V_PATTERN) {
        high = RC5_PATTERN_MAX;
        by = by > 0 ? 1 : -1;
    }
    to = s->value[which] != RC5_NONE ? s->value[which] : which == RC5_V_PATTERN ? 0 : 64;
    to += by;
    return rc5_value(s, which, (uint8_t)(to < 0 ? 0 : to > high ? high : to), now);
}

/* The expression pedal, 0-127. */
static inline uint16_t rc5_pedal(rc5_t *s, uint8_t value, uint32_t now)
{
    uint8_t which = s->set[RC5_S_PEDAL];

    if (s->setup || s->clearing || !which || value == s->value[which - 1]) return 0;
    return rc5_value(s, which - 1, value, now);
}

/* What goes away by itself. Sends nothing. */
static inline void rc5_tick(rc5_t *s, uint32_t now)
{
    if (s->knob && (uint32_t)(now - s->moved) >= RC5_KNOB_MS) s->knob = 0;
    if (s->clearing && (uint32_t)(now - s->turned) >= RC5_CLEAR_MS) s->clearing = 0;
    if (s->tempo && (uint32_t)(now - s->turned) >= RC5_TEMPO_MS) s->tempo = 0;
    if (s->browsing && (uint32_t)(now - s->turned) >= RC5_BROWSE_MS) rc5_stop_browsing(s);
}

/* What the screen needs */
typedef struct {
    rc5_t s;
    uint8_t dots, red;  /* battery */
    uint8_t leaving;    /* EDIT is being held */
} rc5_view_t;

#endif
