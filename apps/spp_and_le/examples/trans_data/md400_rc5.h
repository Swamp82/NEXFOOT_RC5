/* BOSS RC-5 remote: the behaviour, with no hardware in it. tests/test_rc5.c runs it on a PC.
 *
 * Program Change numbers 1-99 choose memories 1-99; as every MIDI program number, they are sent
 * as 0-98. Everything else goes through the RC-5's CC#80 to CC#87, which do nothing until they
 * are assigned once in its SETUP > CONTROL menu. The assignments expected here:
 *   80 TRK PLY/STP   81 TRK CLEAR    82 TRK UND/RED   83 RHYTHM P/S
 *   84 TAP TEMPO     85 TRK LEVEL1   86 RHYTHM LEV1   87 PATTERN
 * The RC-5 has no overdub function for a CC. The pedal shows what it last sent, not what the
 * RC-5 confirms. */
#ifndef MD400_RC5_H
#define MD400_RC5_H
#include <stdint.h>

#define RC5_MEMORIES    99
#define RC5_NONE        0xff
#define RC5_BROWSE_MS   8000  /* a memory that was dialled but not loaded is dropped after this */
#define RC5_CLEAR_MS    10000 /* the clear question closes by itself, so a later step on A can't clear */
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
#define RC5_CC(c, v)    ((uint16_t)(0x8000 | (c) << 8 | (v)))
#define RC5_SWITCH(c)   RC5_CC(c, 127)

enum { RC5_A = 1, RC5_B, RC5_C, RC5_D }; /* footswitches */
/* places in value[] */
enum { RC5_V_LOOP, RC5_V_RHYTHM, RC5_V_PATTERN, RC5_VALUES };
/* what was sent last, for the screen */
enum { RC5_SENT_MEMORY, RC5_SENT_CLEAR, RC5_SENT_UNDO, RC5_SENT_PLAY };

typedef struct {
    uint8_t loaded;   /* last memory sent, 1-99, or RC5_NONE */
    uint8_t shown;    /* on the screen: differs from loaded while browsing */
    uint8_t settings; /* the MIDI channel page is open */
    uint8_t channel;  /* 0-15 */
    uint8_t failed;   /* the channel could not be stored */
    uint8_t clearing; /* asking whether to clear the loop */
    uint8_t sent;     /* RC5_SENT_MEMORY and so on */
    uint8_t knob;     /* value on the screen: its place in value[] + 1, 0 none */
    uint8_t controls; /* the control screen is open */
    uint8_t value[RC5_VALUES]; /* as last sent, or RC5_NONE: the RC-5 has its own */
    uint32_t turned;  /* when knob 1 last moved or the clear question opened, in ms */
    uint32_t moved;   /* the same for the other knobs and the pedal */
} rc5_t;

/* The bytes on the wire, at most 6: one or two messages of size[] bytes. Returns how many. */
static inline uint8_t rc5_midi(uint16_t message, uint8_t channel, uint8_t midi[2][3], uint8_t *size)
{
    uint8_t control = (message >> 8) & 0x7f;

    if (!message) return 0;
    if (!(message & 0x8000)) {
        midi[0][0] = 0xC0 | channel;
        midi[0][1] = (uint8_t)((message & 0x7f) - 1);
        *size = 2;
        return 1;
    }
    midi[0][0] = midi[1][0] = 0xB0 | channel;
    midi[0][1] = midi[1][1] = control;
    midi[0][2] = message & 0x7f;
    midi[1][2] = 0; /* the release; right away, because holding has other functions on the RC-5 */
    *size = 3;
    return control < RC5_CC_LEVELS ? 2 : 1;
}

static inline void rc5_forget(rc5_t *s)
{
    uint8_t i;
    for (i = 0; i < RC5_VALUES; ++i) s->value[i] = RC5_NONE;
    s->knob = 0;
}

static inline void rc5_init(rc5_t *s, uint8_t channel)
{
    rc5_forget(s);
    s->clearing = s->sent = s->controls = 0;
    s->settings = s->failed = 0;
    s->loaded = RC5_NONE;
    s->shown = 1;
    s->channel = channel & 15;
    s->turned = s->moved = 0;
}

/* Something is on the screen that has not been sent. True after power-on too. */
static inline uint8_t rc5_waiting(const rc5_t *s)
{
    return s->shown != s->loaded;
}

static inline uint8_t rc5_wrap(uint8_t memory, int by)
{
    int to = ((int)memory - 1 + by) % RC5_MEMORIES;
    return (uint8_t)((to < 0 ? to + RC5_MEMORIES : to) + 1);
}

static inline uint16_t rc5_load(rc5_t *s, uint8_t memory)
{
    rc5_forget(s); /* the memory brings its own settings */
    s->sent = RC5_SENT_MEMORY;
    s->failed = 0;
    s->loaded = s->shown = memory;
    return RC5_PC(memory);
}

static inline void rc5_channel_turn(rc5_t *s, int by)
{
    int to = (int)s->channel + by;
    s->channel = (uint8_t)(to < 0 ? 0 : to > 15 ? 15 : to);
}

static inline void rc5_stop_browsing(rc5_t *s)
{
    if (s->loaded != RC5_NONE) s->shown = s->loaded;
}

/* A and B were pressed together. */
static inline void rc5_open_controls(rc5_t *s)
{
    if (s->settings || s->clearing || s->controls) return;
    rc5_stop_browsing(s);
    s->knob = s->failed = 0;
    s->controls = 1;
}

/* These act when pressed, because timing matters. The others also have a hold or a combination,
 * so they act on release. */
static inline uint8_t rc5_at_once(const rc5_t *s, uint8_t control)
{
    return control == RC5_D || (s->controls && !s->settings && control != RC5_C);
}

/* A switch was used. Returns what to send. */
static inline uint16_t rc5_press(rc5_t *s, uint8_t control, uint8_t held, uint32_t now)
{
    if (control == RC5_D) { /* on every page: a loop must always be easy to stop */
        s->sent = RC5_SENT_PLAY;
        s->knob = s->failed = 0;
        return RC5_SWITCH(RC5_CC_PLAY);
    }
    if (s->clearing) {
        if (control == RC5_A && !held) {
            s->clearing = 0;
            s->sent = RC5_SENT_CLEAR;
            return RC5_SWITCH(RC5_CC_CLEAR);
        }
        if (control == RC5_B) s->clearing = 0;
        return 0;
    }
    if (s->settings) {
        if (control == RC5_A) rc5_channel_turn(s, -1);
        if (control == RC5_B) rc5_channel_turn(s, 1);
        return 0;
    }
    if (s->controls) {
        if (control == RC5_C) s->controls = 0;
        return held ? 0 : control == RC5_A ? RC5_SWITCH(RC5_CC_RHYTHM) :
               control == RC5_B ? RC5_SWITCH(RC5_CC_TAP) : 0;
    }
    switch (control) {
    case RC5_A:
        return rc5_load(s, rc5_waiting(s) ? s->shown : rc5_wrap(s->shown, held ? -10 : -1));
    case RC5_B:
        if (rc5_waiting(s) && s->loaded != RC5_NONE) { /* cancel */
            s->shown = s->loaded;
            return 0;
        }
        return rc5_load(s, rc5_wrap(s->shown, held ? 10 : 1));
    case RC5_C:
        s->knob = s->failed = 0;
        if (held) {
            rc5_stop_browsing(s); /* the question is about the loaded memory */
            s->clearing = 1;
            s->turned = now;
            return 0;
        }
        s->sent = RC5_SENT_UNDO;
        return RC5_SWITCH(RC5_CC_UNDO);
    default:
        return 0;
    }
}

static inline uint16_t rc5_value(rc5_t *s, uint8_t which, uint8_t value, uint32_t now)
{
    s->knob = s->controls ? 0 : which + 1; /* the control screen shows every value */
    s->moved = now;
    s->failed = 0;
    if (s->value[which] == value) return 0; /* at the end */
    s->value[which] = value;
    return RC5_CC(RC5_CC_LEVELS + which, value);
}

/* Knob 1 only changes the screen; switch A then loads. Knobs 2-4: loop level, rhythm level,
 * pattern. Their real positions are unknown until they are sent once, so the levels start in the
 * middle, which is the RC-5's default of 100 out of 200, and the pattern at the first. */
static inline uint16_t rc5_turn(rc5_t *s, uint8_t knob, int by, uint32_t now)
{
    uint8_t which = knob - 2, high = 127;
    int to;

    if (s->settings) {
        if (knob == 1) rc5_channel_turn(s, by > 0 ? 1 : -1);
        return 0;
    }
    if (knob < 1 || knob > 4 || s->clearing) return 0;
    if (knob == 1) {
        if (s->controls) return 0;
        s->shown = rc5_wrap(s->shown, by);
        s->turned = now;
        s->failed = s->knob = 0;
        return 0;
    }
    if (which == RC5_V_PATTERN) {
        high = RC5_PATTERN_MAX;
        by = by > 0 ? 1 : -1;
    }
    to = s->value[which] != RC5_NONE ? s->value[which] : which == RC5_V_PATTERN ? 0 : 64;
    to += by;
    return rc5_value(s, which, (uint8_t)(to < 0 ? 0 : to > high ? high : to), now);
}

/* The expression pedal, 0-127: the loop level, like knob 2. */
static inline uint16_t rc5_pedal(rc5_t *s, uint8_t value, uint32_t now)
{
    if (s->settings || s->clearing || value == s->value[RC5_V_LOOP]) return 0;
    return rc5_value(s, RC5_V_LOOP, value, now);
}

static inline void rc5_tick(rc5_t *s, uint32_t now)
{
    if (s->knob && (uint32_t)(now - s->moved) >= RC5_KNOB_MS) s->knob = 0;
    if (s->clearing) {
        if ((uint32_t)(now - s->turned) >= RC5_CLEAR_MS) s->clearing = 0;
        return;
    }
    if (!s->settings && s->loaded != RC5_NONE && rc5_waiting(s) &&
        (uint32_t)(now - s->turned) >= RC5_BROWSE_MS) {
        s->shown = s->loaded;
    }
}

/* What the screen needs */
typedef struct {
    rc5_t s;
    uint8_t dots, red;  /* battery */
    uint8_t leaving;    /* EDIT is being held */
} rc5_view_t;

#endif
