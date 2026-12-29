/* BOSS RC-5 remote: the behaviour, with no hardware in it. tests/test_rc5.c runs it on a PC.
 *
 * Program Change numbers 1-99 choose memories 1-99; as every MIDI program number, they are sent
 * as 0-98. STOP and START ALL are the MIDI Stop and Start messages. Everything else goes through
 * the RC-5's CC#80 to CC#87. What each of them does is chosen twice: in this pedal's setup menu
 * and, the same, in the RC-5's SETUP > CONTROL menu, where they are all OFF at first.
 * The RC-5 has no overdub function for a CC. Its TRK STOP is a setting: how a loop stops.
 * The pedal shows what it last sent, not what the RC-5 confirms. */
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

#define RC5_CC_FIRST    80
#define RC5_CCS         8

/* What to send: 0 for nothing. */
#define RC5_PC(memory)  ((uint16_t)(0x0100 | (memory)))
#define RC5_REALTIME(b) ((uint16_t)(0x0200 | (b)))
#define RC5_CC(c, v)    ((uint16_t)(0x8000 | (c) << 8 | (v)))
#define RC5_SWITCH(c)   ((uint16_t)(RC5_CC(c, 127) | 0x80)) /* a press and a release */
#define RC5_START       RC5_REALTIME(0xFA)
#define RC5_STOP        RC5_REALTIME(0xFC)

enum { RC5_A, RC5_B, RC5_C, RC5_D, RC5_SWITCHES }; /* footswitches */

/* What a switch, knob or pedal can do. The numbers are stored on the pedal: only add at the end. */
enum { RC5_F_OFF, RC5_F_PLAY, RC5_F_STOP, RC5_F_CLEAR, RC5_F_UNDO, RC5_F_TAP, RC5_F_RHYTHM,
       RC5_F_UP, RC5_F_DOWN, RC5_F_UP_10, RC5_F_DOWN_10, RC5_F_START,
       /* from here on, the RC-5's list */
       RC5_F_TRK_LEVEL1, RC5_F_TRK_LEVEL2, RC5_F_RHY_LEVEL1, RC5_F_RHY_LEVEL2, RC5_F_MEM_LEVEL1, RC5_F_MEM_LEVEL2,
       RC5_F_PATTERN, RC5_F_KIT, RC5_F_REVERB, RC5_F_TONE_LOW, RC5_F_TONE_HIGH, RC5_F_FADE_TIME,
       RC5_F_REVERSE, RC5_F_1SHOT, RC5_F_RHY_PLAY, RC5_F_RHY_STOP, RC5_F_TEMPO_UP, RC5_F_TEMPO_DOWN,
       RC5_F_FILL, RC5_F_VARIATION, RC5_F_PART1, RC5_F_PART2, RC5_F_PART3, RC5_F_PART4, RC5_F_VAR_CHANGE,
       RC5_F_REC_ACTION, RC5_F_DUB_MODE, RC5_F_AUTO_REC, RC5_F_TRK_START, RC5_F_TRK_STOP,
       RC5_F_RHY_START, RC5_F_RHY_END, RC5_F_REC_COUNT, RC5_F_PLAY_COUNT, RC5_F_MEM_INC, RC5_F_MEM_DEC, RC5_FUNCTIONS };

/* How they are sent */
enum { RC5_OWN,    /* without a CC */
       RC5_BUTTON, /* 127 and then 0 */
       RC5_CHOICE, /* a switch steps through the options, a knob sends any value */
       RC5_LEVEL   /* only for knobs and the pedal */ };

typedef struct {
    uint8_t kind;
    uint8_t top;   /* the last value; for a choice, the last option */
    uint8_t start; /* the RC-5's default: where a knob or a choice starts after a memory change */
} rc5_kind_t;

/* Roland publishes the values of PATTERN only: they count from 0. The choices are sent in the same
 * way, which has not been confirmed on an RC-5. */
static inline const rc5_kind_t *rc5_kind(uint8_t function)
{
    static const rc5_kind_t kinds[RC5_FUNCTIONS] = {
        [RC5_F_PLAY] = {RC5_BUTTON, 0, 0}, [RC5_F_CLEAR] = {RC5_BUTTON, 0, 0}, [RC5_F_UNDO] = {RC5_BUTTON, 0, 0},
        [RC5_F_TAP] = {RC5_BUTTON, 0, 0}, [RC5_F_RHYTHM] = {RC5_BUTTON, 0, 0}, [RC5_F_REVERSE] = {RC5_BUTTON, 0, 0},
        [RC5_F_RHY_PLAY] = {RC5_BUTTON, 0, 0}, [RC5_F_RHY_STOP] = {RC5_BUTTON, 0, 0},
        [RC5_F_MEM_INC] = {RC5_BUTTON, 0, 0}, [RC5_F_MEM_DEC] = {RC5_BUTTON, 0, 0},
        [RC5_F_TEMPO_UP] = {RC5_BUTTON, 0, 0}, [RC5_F_TEMPO_DOWN] = {RC5_BUTTON, 0, 0},
        [RC5_F_TRK_LEVEL1] = {RC5_LEVEL, 127, 64}, [RC5_F_TRK_LEVEL2] = {RC5_LEVEL, 127, 127},
        [RC5_F_RHY_LEVEL1] = {RC5_LEVEL, 127, 64}, [RC5_F_RHY_LEVEL2] = {RC5_LEVEL, 127, 127},
        [RC5_F_MEM_LEVEL1] = {RC5_LEVEL, 127, 64}, [RC5_F_MEM_LEVEL2] = {RC5_LEVEL, 127, 127},
        [RC5_F_PATTERN] = {RC5_LEVEL, RC5_PATTERN_MAX, 0}, [RC5_F_REVERB] = {RC5_LEVEL, 127, 30},
        [RC5_F_TONE_LOW] = {RC5_LEVEL, 127, 10}, [RC5_F_TONE_HIGH] = {RC5_LEVEL, 127, 10},
        [RC5_F_FADE_TIME] = {RC5_LEVEL, 127, 5},
        [RC5_F_KIT] = {RC5_CHOICE, 6, 0}, [RC5_F_1SHOT] = {RC5_CHOICE, 1, 0}, [RC5_F_FILL] = {RC5_CHOICE, 1, 1},
        [RC5_F_VARIATION] = {RC5_CHOICE, 1, 0}, [RC5_F_PART1] = {RC5_CHOICE, 1, 1}, [RC5_F_PART2] = {RC5_CHOICE, 1, 1},
        [RC5_F_PART3] = {RC5_CHOICE, 1, 1}, [RC5_F_PART4] = {RC5_CHOICE, 1, 0}, [RC5_F_VAR_CHANGE] = {RC5_CHOICE, 1, 0},
        [RC5_F_REC_ACTION] = {RC5_CHOICE, 1, 1}, [RC5_F_DUB_MODE] = {RC5_CHOICE, 1, 0}, [RC5_F_AUTO_REC] = {RC5_CHOICE, 1, 0},
        [RC5_F_TRK_START] = {RC5_CHOICE, 1, 0}, [RC5_F_TRK_STOP] = {RC5_CHOICE, 2, 0}, [RC5_F_RHY_START] = {RC5_CHOICE, 2, 0},
        [RC5_F_RHY_END] = {RC5_CHOICE, 2, 1}, [RC5_F_REC_COUNT] = {RC5_CHOICE, 1, 0}, [RC5_F_PLAY_COUNT] = {RC5_CHOICE, 1, 0}};
    return &kinds[function];
}

/* The settings: places in set[]. The order is stored on the pedal. */
enum { RC5_S_PRESS, RC5_S_HOLD, /* of A, then B, C and D */
       RC5_S_AB = 2 * RC5_SWITCHES, RC5_S_CD, RC5_S_KNOB_2, RC5_S_KNOB_3, RC5_S_KNOB_4, RC5_S_PEDAL,
       RC5_S_PAIR, /* how long to wait for the second switch of a pair, in 10 ms */
       RC5_S_CHANNEL, RC5_S_CC, /* the functions of CC#80 to 87 */ RC5_SETTINGS = RC5_S_CC + RC5_CCS };
#define RC5_OLD_SETTINGS RC5_S_CC /* 0.1.2 and 0.1.3 stored these, with other numbers for the knobs */

/* The setup menu: switches A-D choose a page, and each knob changes its own column. Pressing D
 * again goes on to the pages for CC#80-83 and CC#84-87. */
enum { RC5_PAGE_PRESS, RC5_PAGE_HOLD, RC5_PAGE_PAIRS, RC5_PAGE_KNOBS, RC5_PAGE_CC_80, RC5_PAGE_CC_84, RC5_PAGES };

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
    uint8_t knob;     /* the function whose value is on the screen, or RC5_F_OFF */
    uint8_t value[RC5_FUNCTIONS]; /* as last sent, or RC5_NONE: the RC-5 has its own */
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
    return message & 0x80 ? 2 : 1;
}

/* The controller that has this function, or 0 */
static inline uint8_t rc5_cc(const rc5_t *s, uint8_t function)
{
    uint8_t i;
    for (i = 0; i < RC5_CCS; ++i) if (s->set[RC5_S_CC + i] == function) return RC5_CC_FIRST + i;
    return 0;
}

/* Can it be sent? */
static inline uint8_t rc5_ready(const rc5_t *s, uint8_t function)
{
    return rc5_kind(function)->kind == RC5_OWN || rc5_cc(s, function);
}

/* Can this setting have this function? */
static inline uint8_t rc5_fits(uint8_t item, uint8_t function)
{
    uint8_t kind = rc5_kind(function)->kind;
    if (function == RC5_F_OFF) return 1;
    if (item >= RC5_S_CC) return kind != RC5_OWN;
    if (item < RC5_S_KNOB_2) return kind != RC5_LEVEL;
    return kind == RC5_LEVEL || kind == RC5_CHOICE;
}

/* Is this stored setup usable? */
static inline uint8_t rc5_valid(const uint8_t *set)
{
    uint8_t i;
    for (i = 0; i < RC5_SETTINGS; ++i) {
        if (i == RC5_S_PAIR ? set[i] < 3 || set[i] > 15 : i == RC5_S_CHANNEL ? set[i] > 15 :
            set[i] >= RC5_FUNCTIONS || !rc5_fits(i, set[i])) return 0;
    }
    return 1;
}

/* Take over a setup of 0.1.2 or 0.1.3. set[] holds the standard one. Returns 0 if it is unusable. */
static inline uint8_t rc5_upgrade(uint8_t *set, const uint8_t *old)
{
    static const uint8_t knobs[4] = {RC5_F_OFF, RC5_F_TRK_LEVEL1, RC5_F_RHY_LEVEL1, RC5_F_PATTERN};
    uint8_t i;
    for (i = 0; i < RC5_OLD_SETTINGS; ++i) {
        if (i < RC5_S_KNOB_2 || i > RC5_S_PEDAL) set[i] = old[i];
        else if (old[i] < 4) set[i] = knobs[old[i]];
        else return 0;
    }
    return rc5_valid(set);
}

static inline void rc5_forget(rc5_t *s)
{
    uint8_t i;
    for (i = 0; i < RC5_FUNCTIONS; ++i) s->value[i] = RC5_NONE;
    s->knob = 0;
    s->bpm = 0;
    s->beats = RC5_NONE;
}

static inline void rc5_init(rc5_t *s)
{
    static const uint8_t standard[RC5_SETTINGS] = {
        RC5_F_PLAY, RC5_F_OFF, RC5_F_STOP, RC5_F_CLEAR, RC5_F_TAP, RC5_F_RHYTHM, RC5_F_UNDO, RC5_F_OFF,
        RC5_F_UP, RC5_F_DOWN, RC5_F_TRK_LEVEL1, RC5_F_RHY_LEVEL1, RC5_F_PATTERN, RC5_F_TRK_LEVEL1, 6, 0,
        RC5_F_PLAY, RC5_F_CLEAR, RC5_F_UNDO, RC5_F_RHYTHM, RC5_F_TAP, RC5_F_TRK_LEVEL1, RC5_F_RHY_LEVEL1, RC5_F_PATTERN};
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
        return RC5_SWITCH(rc5_cc(s, RC5_F_TAP));
    }
    beat = 16 * (beat < 100 ? 100 : beat);
    off = beat > s->beat ? beat - s->beat : s->beat - beat;
    if (4 * off > s->beat) s->beats = 0;
    s->beat = (uint16_t)((s->beat * (uint32_t)s->beats + beat) / (s->beats + 1u));
    if (s->beats < 7) s->beats++;
    beat = (16 * 60000u + s->beat / 2) / s->beat;
    s->bpm = (uint16_t)(beat < 40 ? 40 : beat > 300 ? 300 : beat);
    return RC5_SWITCH(rc5_cc(s, RC5_F_TAP));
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
    const rc5_kind_t *kind = rc5_kind(function);
    uint8_t value;

    if (!rc5_ready(s, function)) { /* no controller has it: only say so */
        s->knob = s->failed = 0;
        s->sent = function;
        return 0;
    }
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
        if (function == RC5_F_STOP) return RC5_STOP;
        if (function == RC5_F_START) return RC5_START;
        if (function == RC5_F_MEM_INC || function == RC5_F_MEM_DEC) { /* the RC-5 chooses: ours is a guess */
            rc5_forget(s);
            if (s->loaded != RC5_NONE) s->loaded = rc5_wrap(s->loaded, function == RC5_F_MEM_INC ? 1 : -1);
            rc5_stop_browsing(s);
        }
        if (function == RC5_F_TEMPO_UP || function == RC5_F_TEMPO_DOWN) s->bpm = 0;
        if (kind->kind == RC5_BUTTON) return RC5_SWITCH(rc5_cc(s, function));
        value = s->value[function] == RC5_NONE ? kind->start : s->value[function];
        s->value[function] = value >= kind->top ? 0 : value + 1;
        return RC5_CC(rc5_cc(s, function), s->value[function]);
    }
}

/* These always act on the press, because timing matters. With one of the others, a switch that
 * also has a hold function waits for the release, so that a hold does not do both. */
static inline uint8_t rc5_urgent(uint8_t function)
{
    return function == RC5_F_PLAY || function == RC5_F_STOP || function == RC5_F_START ||
           function == RC5_F_TAP || function == RC5_F_RHYTHM || function == RC5_F_RHY_PLAY ||
           function == RC5_F_RHY_STOP || function == RC5_F_REVERSE;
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
    return page >= RC5_PAGE_CC_80 ? (uint8_t)(RC5_S_CC + 4 * (page - RC5_PAGE_CC_80) + column) :
           page < RC5_PAGE_PAIRS ? (uint8_t)(2 * column + page) : other[page - RC5_PAGE_PAIRS][column];
}

/* The setup menu's order: OFF, the RC-5's list exactly as in its manual, then what needs no CC. */
static inline uint8_t rc5_listed(uint8_t place)
{
    static const uint8_t order[RC5_FUNCTIONS] = {RC5_F_OFF,
        RC5_F_PLAY, RC5_F_CLEAR, RC5_F_UNDO, RC5_F_REVERSE, RC5_F_TRK_LEVEL1, RC5_F_TRK_LEVEL2, RC5_F_TAP,
        RC5_F_TEMPO_UP, RC5_F_TEMPO_DOWN, RC5_F_RHYTHM, RC5_F_RHY_PLAY, RC5_F_RHY_STOP, RC5_F_RHY_LEVEL1,
        RC5_F_RHY_LEVEL2, RC5_F_MEM_INC, RC5_F_MEM_DEC, RC5_F_MEM_LEVEL1, RC5_F_MEM_LEVEL2, RC5_F_1SHOT,
        RC5_F_REC_ACTION, RC5_F_DUB_MODE, RC5_F_AUTO_REC, RC5_F_TRK_START, RC5_F_TRK_STOP, RC5_F_FADE_TIME,
        RC5_F_REVERB, RC5_F_PATTERN, RC5_F_VARIATION, RC5_F_VAR_CHANGE, RC5_F_KIT, RC5_F_RHY_START,
        RC5_F_RHY_END, RC5_F_REC_COUNT, RC5_F_PLAY_COUNT, RC5_F_FILL, RC5_F_PART1, RC5_F_PART2, RC5_F_PART3,
        RC5_F_PART4, RC5_F_TONE_LOW, RC5_F_TONE_HIGH,
        RC5_F_STOP, RC5_F_UP, RC5_F_DOWN, RC5_F_UP_10, RC5_F_DOWN_10, RC5_F_START};
    return order[place];
}

/* To the next choice. Switches and knobs only get functions that a controller has. The list for the
 * controllers is long, so there a faster turn goes further. */
static inline void rc5_setup_turn(rc5_t *s, uint8_t column, int by)
{
    uint8_t item = rc5_setting(s->page, column);
    int step = by > 0 ? 1 : -1, count = item >= RC5_S_CC ? by * step : 1, to = s->set[item] + step;
    uint8_t function;

    if (item == RC5_S_PAIR || item == RC5_S_CHANNEL) {
        if (to >= (item == RC5_S_PAIR ? 3 : 0) && to <= 15) s->set[item] = (uint8_t)to;
        return;
    }
    for (to = 0; rc5_listed((uint8_t)to) != s->set[item];) to++;
    for (to += step; count && to >= 0 && to < RC5_FUNCTIONS; to += step) {
        function = rc5_listed((uint8_t)to);
        if (!rc5_fits(item, function) || (item < RC5_S_CC && !rc5_ready(s, function))) continue;
        s->set[item] = function;
        --count;
    }
}

static inline void rc5_open_setup(rc5_t *s)
{
    rc5_stop_browsing(s);
    rc5_finish(s);
    s->knob = s->failed = 0;
    s->tempo = 0;
    s->sent = RC5_F_OFF;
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
        s->page = i < RC5_D || s->page < RC5_PAGE_KNOBS || s->page == RC5_PAGES - 1 ? i : s->page + 1;
        return 0;
    }
    if (s->clearing) {
        if (i > RC5_B) return 0;
        s->clearing = 0;
        if (i == RC5_B) return 0;
        s->sent = RC5_F_CLEAR;
        return RC5_SWITCH(rc5_cc(s, RC5_F_CLEAR));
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
            if (s->set[2 * i + RC5_S_HOLD] == RC5_F_TAP && rc5_cc(s, RC5_F_TAP)) rc5_open_tempo(s, i, now);
            else message = rc5_run(s, s->set[2 * i + RC5_S_HOLD], now);
        }
        if (message) return message;
    }
    return 0;
}

static inline uint16_t rc5_value(rc5_t *s, uint8_t function, uint8_t value, uint32_t now)
{
    s->knob = function;
    s->moved = now;
    s->failed = 0;
    if (!rc5_ready(s, function) || s->value[function] == value) return 0; /* or at the end */
    s->value[function] = value;
    return RC5_CC(rc5_cc(s, function), value);
}

/* The last value a knob or pedal sends. A choice goes on past its last option, on purpose: how the
 * RC-5 divides the values is not published, and this way they can all be tried. */
static inline uint8_t rc5_top(uint8_t function)
{
    return rc5_kind(function)->kind == RC5_LEVEL ? rc5_kind(function)->top : 127;
}

/* Knobs 1-4. Knob 1 only changes the screen; switch A then loads. The real values are unknown
 * until they are sent once, so the levels start in the middle, which is the RC-5's default of
 * 100 out of 200, and the pattern at the first. */
static inline uint16_t rc5_turn(rc5_t *s, uint8_t knob, int by, uint32_t now)
{
    uint8_t which;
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
    if (which == RC5_F_OFF) return 0;
    if (which == RC5_F_PATTERN || rc5_kind(which)->kind == RC5_CHOICE) by = by > 0 ? 1 : -1;
    to = (s->value[which] != RC5_NONE ? s->value[which] : rc5_kind(which)->start) + by;
    return rc5_value(s, which, (uint8_t)(to < 0 ? 0 : to > rc5_top(which) ? rc5_top(which) : to), now);
}

/* The expression pedal, 0-127. */
static inline uint16_t rc5_pedal(rc5_t *s, uint8_t value, uint32_t now)
{
    uint8_t which = s->set[RC5_S_PEDAL];

    if (s->setup || s->clearing || which == RC5_F_OFF || !rc5_ready(s, which)) return 0;
    value = (uint8_t)(value * (rc5_top(which) + 1) / 128);
    return value == s->value[which] ? 0 : rc5_value(s, which, value, now);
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
