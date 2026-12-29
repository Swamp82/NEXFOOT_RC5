/* cc -Wall -Wextra -Werror tests/test_rc5.c -o /tmp/t && /tmp/t */
#include <stdio.h>
#include "../apps/spp_and_le/examples/trans_data/md400_rc5.h"

static int failed;
#define IS(got, want) do { int g_ = (got), w_ = (want); if (g_ != w_) { \
    printf("line %d: %s is %d, expected %d\n", __LINE__, #got, g_, w_); failed = 1; } } while (0)

static rc5_t s;
static uint32_t t;

/* A short press, 100 ms: everything it sends must come as one message. */
static int tap(uint8_t i)
{
    int sent = rc5_down(&s, i, t), more, count = sent != 0, step;
    for (step = 0; step < 5; ++step) {
        t += 20;
        more = rc5_wait(&s, t);
        if (more) sent = more, count++;
    }
    more = rc5_up(&s, i, t);
    if (more) sent = more, count++;
    t += 200;
    return count > 1 ? -count : sent;
}

static int hold(uint8_t i) /* only what the hold itself sends */
{
    int sent, up;
    rc5_down(&s, i, t);
    for (up = 0; up < 40; ++up) t += 20, rc5_wait(&s, t);
    t += 120;
    sent = rc5_wait(&s, t);
    IS(rc5_wait(&s, t + 5000), 0); /* once */
    IS(rc5_up(&s, i, t), 0);
    t += 200;
    return sent;
}

static int pair(uint8_t a, uint8_t b, uint32_t apart)
{
    int sent;
    IS(rc5_down(&s, a, t), 0);
    t += apart;
    sent = rc5_down(&s, b, t);
    IS(rc5_wait(&s, t + 2000), 0);
    IS(rc5_up(&s, a, t), 0);
    IS(rc5_up(&s, b, t), 0);
    t += 200;
    return sent;
}

int main(void)
{
    uint8_t midi[2][3], size;
    int i, seen[RC5_SETTINGS] = {0};

    /* The bytes: memory 1 is program number 1, which MIDI sends as 0. */
    IS(rc5_midi(0, 0, midi, &size), 0);
    IS(rc5_midi(RC5_PC(1), 0, midi, &size), 1);
    IS(size, 2);
    IS(midi[0][0], 0xC0);
    IS(midi[0][1], 0);
    IS(rc5_midi(RC5_PC(99), 15, midi, &size), 1);
    IS(midi[0][0], 0xCF);
    IS(midi[0][1], 98);
    IS(rc5_midi(RC5_STOP, 5, midi, &size), 1); /* no channel */
    IS(size, 1);
    IS(midi[0][0], 0xFC);
    IS(rc5_midi(RC5_START, 5, midi, &size), 1);
    IS(size, 1);
    IS(midi[0][0], 0xFA);
    for (i = 80; i < 88; ++i) { /* values: once. Switches: press and release */
        IS(rc5_midi(RC5_CC(i, 127), 2, midi, &size), 1);
        IS(rc5_midi(RC5_SWITCH(i), 2, midi, &size), 2);
        IS(size, 3);
        IS(midi[0][0], 0xB2);
        IS(midi[0][1], i);
        IS(midi[0][2], 127);
        IS(midi[1][0], 0xB2);
        IS(midi[1][1], i);
        IS(midi[1][2], 0);
    }

    /* The switches as delivered */
    rc5_init(&s);
    IS(rc5_valid(s.set), 1);
    IS(tap(RC5_A), RC5_SWITCH(80));
    IS(tap(RC5_B), RC5_STOP);
    IS(tap(RC5_C), RC5_SWITCH(84));
    IS(tap(RC5_D), RC5_SWITCH(82));
    IS(s.sent, RC5_F_UNDO);
    IS(hold(RC5_A), 0);
    IS(hold(RC5_C), RC5_SWITCH(83));
    IS(s.loaded, RC5_NONE);

    /* Pairs change the memory and nothing else, in either order. */
    IS(pair(RC5_C, RC5_D, 0), RC5_PC(1)); /* the first step always loads memory 1 */
    IS(pair(RC5_A, RC5_B, 0), RC5_PC(2));
    IS(pair(RC5_B, RC5_A, 59), RC5_PC(3));
    IS(pair(RC5_D, RC5_C, 30), RC5_PC(2));
    IS(pair(RC5_C, RC5_D, 30), RC5_PC(1));
    IS(pair(RC5_C, RC5_D, 30), RC5_PC(99));
    IS(pair(RC5_A, RC5_B, 30), RC5_PC(1));
    for (i = 1; i < 250; ++i) IS(pair(RC5_A, RC5_B, 10), RC5_PC(i % 99 + 1));

    /* REC/PLAY waits exactly the pair time, or less if the switch comes up. */
    IS(rc5_down(&s, RC5_A, t), 0);
    IS(rc5_wait(&s, t + 59), 0);
    IS(rc5_wait(&s, t + 60), RC5_SWITCH(80));
    IS(rc5_down(&s, RC5_B, t + 61), 0); /* too late for a pair */
    IS(rc5_wait(&s, t + 121), RC5_STOP);
    IS(rc5_up(&s, RC5_A, t + 200), 0);
    IS(rc5_up(&s, RC5_B, t + 200), 0);
    IS(rc5_down(&s, RC5_A, t), 0);
    IS(rc5_up(&s, RC5_A, t + 10), RC5_SWITCH(80));
    IS(rc5_wait(&s, t + 100), 0);
    t = 0xffffffe0u; /* the clock wraps */
    IS(rc5_down(&s, RC5_A, t), 0);
    IS(rc5_wait(&s, t + 59), 0);
    IS(rc5_wait(&s, t + 60), RC5_SWITCH(80));
    IS(rc5_up(&s, RC5_A, t + 70), 0);
    t = 1000;
    IS(rc5_down(&s, RC5_B, t), 0); /* B and C are not a pair */
    IS(rc5_down(&s, RC5_C, t), 0);
    IS(rc5_wait(&s, t + 60), RC5_STOP);
    IS(rc5_wait(&s, t + 60), RC5_SWITCH(84));
    IS(rc5_wait(&s, t + 60), 0);
    IS(rc5_up(&s, RC5_B, t + 70), 0);
    IS(rc5_up(&s, RC5_C, t + 70), 0);

    /* Without a pair function there is no wait. */
    s.set[RC5_S_AB] = RC5_F_OFF;
    IS(rc5_down(&s, RC5_A, t), RC5_SWITCH(80));
    IS(rc5_down(&s, RC5_B, t), RC5_STOP);
    IS(rc5_wait(&s, t + 100), 0);
    IS(rc5_up(&s, RC5_A, t + 100), 0);
    IS(rc5_up(&s, RC5_B, t + 100), 0);

    /* A press that isn't urgent waits for the release if there is a hold function. */
    s.set[2 * RC5_A + RC5_S_PRESS] = RC5_F_UNDO;
    s.set[2 * RC5_A + RC5_S_HOLD] = RC5_F_UP_10;
    rc5_load(&s, 95);
    IS(rc5_down(&s, RC5_A, t), 0);
    IS(rc5_wait(&s, t + 899), 0);
    IS(rc5_up(&s, RC5_A, t + 899), RC5_SWITCH(82));
    IS(rc5_down(&s, RC5_A, t), 0);
    IS(rc5_wait(&s, t + 900), RC5_PC(6));
    IS(rc5_up(&s, RC5_A, t + 950), 0);
    s.set[2 * RC5_A + RC5_S_PRESS] = RC5_F_DOWN_10;
    s.set[2 * RC5_A + RC5_S_HOLD] = RC5_F_OFF;
    IS(rc5_down(&s, RC5_A, t), RC5_PC(95));
    IS(rc5_up(&s, RC5_A, t), 0);
    s.set[2 * RC5_A + RC5_S_PRESS] = RC5_F_START;
    IS(tap(RC5_A), RC5_START);
    s.set[2 * RC5_A + RC5_S_PRESS] = RC5_F_OFF;
    IS(tap(RC5_A), 0);

    /* Hold B stops at once and then asks; only a new press on A clears, and only once. */
    rc5_init(&s);
    rc5_load(&s, 14);
    IS(hold(RC5_B), 0);
    IS(s.sent, RC5_F_STOP);
    IS(s.clearing, 1);
    IS(rc5_turn(&s, 1, 3, t), 0);
    IS(s.shown, 14);
    IS(rc5_turn(&s, 2, 1, t), 0);
    IS(rc5_pedal(&s, 90, t), 0);
    IS(tap(RC5_C), 0);
    IS(tap(RC5_D), 0);
    IS(s.clearing, 1);
    IS(tap(RC5_A), RC5_SWITCH(81));
    IS(s.clearing, 0);
    IS(s.sent, RC5_F_CLEAR);
    IS(tap(RC5_A), RC5_SWITCH(80));
    hold(RC5_B);
    IS(tap(RC5_B), 0);
    IS(s.clearing, 0);
    hold(RC5_B);
    rc5_tick(&s, s.turned + RC5_CLEAR_MS - 1);
    IS(s.clearing, 1);
    rc5_tick(&s, s.turned + RC5_CLEAR_MS);
    IS(s.clearing, 0);
    s.set[2 * RC5_D + RC5_S_PRESS] = RC5_F_CLEAR; /* it asks from everywhere */
    IS(tap(RC5_D), 0);
    IS(s.clearing, 1);
    IS(rc5_down(&s, RC5_A, t), RC5_SWITCH(81));
    IS(rc5_wait(&s, t + 2000), 0);
    IS(rc5_up(&s, RC5_A, t + 2000), 0);

    /* Hold TAP TEMPO: a page where that switch taps at once and the BPM is shown. */
    rc5_init(&s);
    s.set[2 * RC5_C + RC5_S_HOLD] = RC5_F_TAP;
    s.set[2 * RC5_C + RC5_S_PRESS] = RC5_F_UNDO;
    t = 5000;
    IS(hold(RC5_C), 0); /* opening is not a tap */
    IS(s.tempo, RC5_C + 1);
    IS(s.bpm, 0);
    for (i = 0; i < 12; ++i) { /* 120 BPM, with the clock's 10 ms steps */
        IS(rc5_down(&s, RC5_C, t + 10u * (i % 2)), RC5_SWITCH(84));
        IS(rc5_wait(&s, t + 80), 0);
        IS(rc5_up(&s, RC5_C, t + 100), 0);
        if (!i) IS(s.bpm, 0);
        if (i > 3) IS(s.bpm >= 119 && s.bpm <= 121, 1);
        t += 500;
    }
    for (i = 0; i < 2; ++i) rc5_down(&s, RC5_C, t += 1000), rc5_up(&s, RC5_C, t);
    IS(s.bpm, 60); /* a new tempo counts at once, not averaged with the old one */
    rc5_down(&s, RC5_C, t += RC5_BEAT_MS + 1), rc5_up(&s, RC5_C, t);
    IS(s.bpm, 60); /* a pause: the first tap of a new count */
    rc5_down(&s, RC5_C, t += 400), rc5_up(&s, RC5_C, t);
    IS(s.bpm, 150);
    rc5_down(&s, RC5_C, t), rc5_up(&s, RC5_C, t); /* no time at all */
    IS(s.bpm, 300);
    rc5_down(&s, RC5_C, t += RC5_BEAT_MS), rc5_up(&s, RC5_C, t);
    IS(s.bpm, 40);
    IS(rc5_pedal(&s, 90, t), RC5_CC(85, 90)); /* the pedal goes on */
    IS(s.tempo, RC5_C + 1);
    rc5_tick(&s, t + RC5_TEMPO_MS - 1);
    IS(s.tempo, RC5_C + 1);
    rc5_tick(&s, t + RC5_TEMPO_MS);
    IS(s.tempo, 0);
    IS(tap(RC5_C), RC5_SWITCH(82)); /* its press function again */
    hold(RC5_C);
    IS(tap(RC5_D), 0); /* back */
    IS(s.tempo, 0);
    hold(RC5_C);
    IS(tap(RC5_A), RC5_SWITCH(80)); /* the other two do what they always do */
    IS(s.tempo, 0);
    hold(RC5_C);
    IS(pair(RC5_A, RC5_B, 10), RC5_PC(1));
    IS(s.tempo, 0);
    IS(s.bpm, 0); /* a memory has its own tempo */
    hold(RC5_C);
    IS(hold(RC5_B), 0);
    IS(s.clearing, 1);
    IS(s.tempo, 0);
    IS(tap(RC5_B), 0);
    hold(RC5_C);
    IS(rc5_turn(&s, 3, 1, t), RC5_CC(86, 65));
    IS(s.tempo, 0);
    hold(RC5_C);
    rc5_turn(&s, 1, 1, t);
    IS(s.browsing, 1);
    IS(s.tempo, 0);
    hold(RC5_C);
    IS(s.browsing, 0);
    rc5_open_setup(&s);
    IS(s.tempo, 0);
    for (i = 0; i < RC5_SWITCHES; ++i) { /* on every switch */
        rc5_init(&s);
        s.set[2 * i + RC5_S_HOLD] = RC5_F_TAP;
        s.set[2 * i + RC5_S_PRESS] = RC5_F_OFF;
        hold((uint8_t)i);
        IS(s.tempo, i + 1);
        IS(tap((uint8_t)i), RC5_SWITCH(84));
        IS(tap((uint8_t)(i ^ 1)), 0);
        IS(s.tempo, 0);
    }

    /* Browsing sends nothing until A, B goes back, and it times out. */
    rc5_init(&s);
    rc5_turn(&s, 1, 5, 100);
    IS(s.shown, 1); /* starts at memory 1 */
    IS(s.browsing, 1);
    rc5_turn(&s, 1, 3, 100);
    IS(s.shown, 4);
    IS(tap(RC5_A), RC5_PC(4));
    IS(s.browsing, 0);
    IS(tap(RC5_A), RC5_SWITCH(80)); /* and A is REC/PLAY again */
    IS(rc5_turn(&s, 1, -5, 100), 0);
    IS(s.shown, 98);
    IS(tap(RC5_C), RC5_SWITCH(84)); /* C and D go on */
    IS(s.browsing, 1);
    IS(tap(RC5_B), 0);
    IS(s.shown, 4);
    IS(tap(RC5_B), RC5_STOP);
    rc5_turn(&s, 1, 2, 100);
    rc5_turn(&s, 1, -2, 100);
    IS(s.browsing, 0); /* back where it was */
    rc5_turn(&s, 1, 2, 0xfffffff0u);
    rc5_tick(&s, 5);
    IS(s.shown, 6);
    rc5_tick(&s, RC5_BROWSE_MS);
    IS(s.shown, 4);
    rc5_turn(&s, 1, 2, t);
    IS(pair(RC5_C, RC5_D, 10), RC5_PC(3)); /* from the memory that is loaded */
    IS(s.browsing, 0);

    /* Knobs and pedal */
    IS(rc5_turn(&s, 2, 1, 0), RC5_CC(85, 65));
    IS(rc5_turn(&s, 3, 5, 0), RC5_CC(86, 69));
    for (i = 0; i < 40; ++i) rc5_turn(&s, 3, 5, 0);
    IS(s.value[RC5_F_RHY_LEVEL1], 127);
    IS(rc5_turn(&s, 3, 5, 0), 0);
    IS(rc5_turn(&s, 4, 5, 0), RC5_CC(87, 1)); /* patterns one at a time */
    for (i = 0; i < 100; ++i) rc5_turn(&s, 4, 5, 0);
    IS(s.value[RC5_F_PATTERN], RC5_PATTERN_MAX);
    IS(rc5_turn(&s, 5, 1, 0), 0);
    IS(rc5_turn(&s, 0, 1, 0), 0);
    IS(rc5_pedal(&s, 90, 0), RC5_CC(85, 90));
    IS(rc5_pedal(&s, 90, 0), 0);
    IS(rc5_turn(&s, 2, 1, 0), RC5_CC(85, 91)); /* the knob goes on from the pedal */
    IS(s.knob, RC5_F_TRK_LEVEL1);
    rc5_tick(&s, RC5_KNOB_MS);
    IS(s.knob, 0);
    s.set[RC5_S_KNOB_2] = 0;
    IS(rc5_turn(&s, 2, 1, 0), 0);
    s.set[RC5_S_KNOB_2] = RC5_F_PATTERN;
    IS(rc5_turn(&s, 2, -1, 0), RC5_CC(87, 73));
    s.set[RC5_S_PEDAL] = RC5_F_RHY_LEVEL1;
    IS(rc5_pedal(&s, 3, 0), RC5_CC(86, 3));
    s.set[RC5_S_PEDAL] = 0;
    IS(rc5_pedal(&s, 50, 0), 0);
    pair(RC5_A, RC5_B, 0); /* a memory brings its own values */
    IS(rc5_turn(&s, 3, 1, 0), RC5_CC(86, 65));

    /* The setup menu sends nothing, reaches every line and value, and stays valid. */
    rc5_init(&s);
    rc5_down(&s, RC5_D, t); /* a switch that is down when it opens does nothing more */
    rc5_open_setup(&s);
    IS(rc5_wait(&s, t + 2000), 0);
    IS(rc5_up(&s, RC5_D, t + 2000), 0);
    IS(s.page, RC5_PAGE_PRESS);
    for (i = 0; i < RC5_SETTINGS; ++i) { /* every setting has a page and a knob, and nothing else changes */
        int k, page = i / 4, column = i % 4, item, by, count;
        uint8_t before[RC5_SETTINGS], from;
        rc5_init(&s);
        rc5_open_setup(&s);
        for (k = 0; k < 3 && s.page != page; ++k) IS(tap((uint8_t)(page > 3 ? 3 : page)), 0); /* D again: the CC pages */
        IS(s.page, page);
        item = rc5_setting((uint8_t)page, (uint8_t)column);
        IS(seen[item]++, 0);
        for (k = 0; k < RC5_SETTINGS; ++k) before[k] = s.set[k];
        for (by = -1; by < 2; by += 2) { /* to the first choice, then through all of them */
            for (count = 0; count < 100; ++count) {
                from = s.set[item];
                IS(rc5_turn(&s, (uint8_t)(column + 1), by, 0), 0);
                IS(rc5_valid(s.set), 1);
                if (s.set[item] == from) break;
                if (item < RC5_S_PAIR) IS(rc5_ready(&s, s.set[item]), 1); /* only what can be sent */
            }
            if (by < 0) IS(s.set[item], item == RC5_S_PAIR ? 3 : 0);
        }
        IS(count, item >= RC5_S_CC ? 41 : item == RC5_S_CHANNEL ? 15 : item == RC5_S_PAIR ? 12 : item < RC5_S_KNOB_2 ? 11 : 3);
        for (k = 0; k < 20; ++k) rc5_turn(&s, (uint8_t)(column + 1), -5, 0);
        IS(s.set[item], item == RC5_S_PAIR ? 3 : 0);
        for (k = 0; k < RC5_SETTINGS; ++k) if (k != item) IS(s.set[k], before[k]);
    }
    rc5_init(&s);
    rc5_open_setup(&s);
    for (i = RC5_PAGE_KNOBS; i < RC5_PAGES; ++i) IS((tap(RC5_D), s.page), i);
    IS((tap(RC5_D), s.page), RC5_PAGE_KNOBS); /* round again */
    IS((tap(RC5_D), tap(RC5_A), s.page), RC5_PAGE_PRESS);
    IS((tap(RC5_D), s.page), RC5_PAGE_KNOBS);
    tap(RC5_D);
    IS(rc5_setting(s.page, 0), RC5_S_CC);
    IS(rc5_turn(&s, 1, 3, 0), 0); /* a fast turn: 3 further, in the RC-5's order */
    IS(s.set[RC5_S_CC], RC5_F_REVERSE);
    for (i = 0; i < RC5_FUNCTIONS; ++i) { /* the list has every function once */
        int k, times = 0;
        for (k = 0; k < RC5_FUNCTIONS; ++k) times += rc5_listed((uint8_t)k) == i;
        IS(times, 1);
    }
    IS(rc5_setting(RC5_PAGE_PRESS, 3), 2 * RC5_D + RC5_S_PRESS);
    IS(rc5_setting(RC5_PAGE_HOLD, 1), 2 * RC5_B + RC5_S_HOLD);
    IS(rc5_setting(RC5_PAGE_KNOBS, 1), RC5_S_KNOB_2);
    IS(rc5_turn(&s, 0, 1, 0), 0);
    IS(rc5_turn(&s, 5, 1, 0), 0);
    IS(hold(RC5_A), 0);
    IS(rc5_pedal(&s, 9, 0), 0);
    rc5_open_setup(&s);
    IS(s.page, RC5_PAGE_PRESS); /* always starts there */
    s.set[RC5_S_PAIR] = 2;
    IS(rc5_valid(s.set), 0);
    s.set[RC5_S_PAIR] = 6;
    IS(rc5_valid(s.set), 1);
    s.set[0] = RC5_FUNCTIONS;
    IS(rc5_valid(s.set), 0);
    s.set[0] = RC5_F_PATTERN; /* not for a switch */
    IS(rc5_valid(s.set), 0);
    s.set[0] = 0;
    s.set[RC5_S_KNOB_3] = RC5_F_PLAY; /* not for a knob */
    IS(rc5_valid(s.set), 0);
    s.set[RC5_S_KNOB_3] = 0;
    s.set[RC5_S_CC] = RC5_F_UP; /* needs no controller */
    IS(rc5_valid(s.set), 0);

    /* Every function of the RC-5's list, on every controller */
    for (i = 0; i < RC5_FUNCTIONS; ++i) {
        const rc5_kind_t *kind = rc5_kind((uint8_t)i);
        int at, k, want, got;
        if (kind->kind == RC5_OWN) continue;
        for (at = 0; at < RC5_CCS; ++at) {
            rc5_init(&s);
            for (k = 0; k < RC5_CCS; ++k) s.set[RC5_S_CC + k] = RC5_F_OFF;
            s.set[RC5_S_CC + at] = (uint8_t)i;
            s.set[2 * RC5_D + RC5_S_PRESS] = s.set[RC5_S_KNOB_2] = RC5_F_OFF;
            if (kind->kind != RC5_LEVEL) {
                s.set[2 * RC5_D + RC5_S_PRESS] = (uint8_t)i;
                IS(rc5_valid(s.set), 1);
                for (k = 1; k < 9; ++k) { /* a choice starts at the default and goes round */
                    got = tap(RC5_D);
                    if (i == RC5_F_CLEAR) { IS(got, 0); got = tap(RC5_A); }
                    want = kind->kind == RC5_BUTTON ? RC5_SWITCH(80 + at) : RC5_CC(80 + at, (kind->start + k) % (kind->top + 1));
                    IS(got, want);
                }
            }
            if (kind->kind == RC5_LEVEL || kind->kind == RC5_CHOICE) {
                rc5_load(&s, 5);
                s.set[RC5_S_KNOB_2] = s.set[RC5_S_PEDAL] = (uint8_t)i;
                IS(rc5_valid(s.set), 1);
                k = kind->start == 127 ? -1 : 1;
                IS(rc5_turn(&s, 2, k, 0), RC5_CC(80 + at, kind->start + k));
                rc5_pedal(&s, 0, 0);
                IS(rc5_pedal(&s, 127, 0), RC5_CC(80 + at, rc5_top((uint8_t)i)));
                IS(rc5_pedal(&s, 0, 0), RC5_CC(80 + at, 0));
                IS(rc5_turn(&s, 2, -1, 0), 0);
            }
        }
    }

    /* MEMORY INC and DEC: the RC-5 changes the memory, and the number here follows. */
    rc5_init(&s);
    s.set[RC5_S_CC + 7] = s.set[2 * RC5_D + RC5_S_PRESS] = RC5_F_MEM_INC;
    IS(tap(RC5_D), RC5_SWITCH(87));
    IS(s.loaded, RC5_NONE); /* still unknown */
    rc5_load(&s, 98);
    rc5_turn(&s, 2, 1, t);
    IS(tap(RC5_D), RC5_SWITCH(87));
    IS(s.loaded, 99);
    IS(s.shown, 99);
    IS(s.value[RC5_F_TRK_LEVEL1], RC5_NONE);
    IS(tap(RC5_D), RC5_SWITCH(87));
    IS(s.shown, 1);
    s.set[RC5_S_CC + 7] = s.set[2 * RC5_D + RC5_S_PRESS] = RC5_F_MEM_DEC;
    IS(tap(RC5_D), RC5_SWITCH(87));
    IS(s.shown, 99);

    /* A function that no controller has sends nothing, and neither asks nor opens a page. */
    rc5_init(&s);
    for (i = 0; i < RC5_CCS; ++i) s.set[RC5_S_CC + i] = RC5_F_OFF;
    s.set[2 * RC5_C + RC5_S_HOLD] = RC5_F_TAP;
    IS(rc5_valid(s.set), 1);
    for (i = 0; i < RC5_SWITCHES; ++i) IS(tap((uint8_t)i), i == RC5_B ? RC5_STOP : 0);
    IS(hold(RC5_B), 0);
    IS(s.clearing, 0);
    IS(hold(RC5_C), 0);
    IS(s.tempo, 0);
    IS(rc5_turn(&s, 2, 1, t), 0);
    IS(s.knob, RC5_F_TRK_LEVEL1); /* the screen says why */
    rc5_tick(&s, t + RC5_KNOB_MS);
    IS(rc5_pedal(&s, 50, t), 0);
    IS(s.knob, 0);
    IS(pair(RC5_A, RC5_B, 0), RC5_PC(1));

    /* The setup of 0.1.3 carries over. */
    {
        uint8_t old[RC5_OLD_SETTINGS] = {5, 6, 2, 3, 5, 5, 11, 10, 7, 8, 3, 0, 1, 2, 9, 4};
        rc5_init(&s);
        IS(rc5_upgrade(s.set, old), 1);
        for (i = 0; i < RC5_S_KNOB_2; ++i) IS(s.set[i], old[i]);
        IS(s.set[RC5_S_KNOB_2], RC5_F_PATTERN);
        IS(s.set[RC5_S_KNOB_3], RC5_F_OFF);
        IS(s.set[RC5_S_KNOB_4], RC5_F_TRK_LEVEL1);
        IS(s.set[RC5_S_PEDAL], RC5_F_RHY_LEVEL1);
        IS(s.set[RC5_S_PAIR], 9);
        IS(s.set[RC5_S_CHANNEL], 4);
        IS(s.set[RC5_S_CC], RC5_F_PLAY);
        IS(s.set[RC5_S_CC + 7], RC5_F_PATTERN);
        old[RC5_S_KNOB_3] = 4;
        IS(rc5_upgrade(s.set, old), 0);
    }

    puts(failed ? "FAILED" : "RC-5 logic: all passed");
    return failed;
}
