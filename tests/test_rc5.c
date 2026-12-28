/* cc -Wall -Wextra -Werror tests/test_rc5.c -o /tmp/t && /tmp/t */
#include <stdio.h>
#include "../apps/spp_and_le/examples/trans_data/md400_rc5.h"

static int failed;
#define IS(got, want) do { int g_ = (got), w_ = (want); if (g_ != w_) { \
    printf("line %d: %s is %d, expected %d\n", __LINE__, #got, g_, w_); failed = 1; } } while (0)

int main(void)
{
    rc5_t s;
    uint8_t midi[2][3], size;
    int i;

    /* The bytes: memory 1 is program number 1, which MIDI sends as 0. */
    IS(rc5_midi(0, 0, midi, &size), 0);
    IS(rc5_midi(RC5_PC(1), 0, midi, &size), 1);
    IS(size, 2);
    IS(midi[0][0], 0xC0);
    IS(midi[0][1], 0);
    IS(rc5_midi(RC5_PC(99), 15, midi, &size), 1);
    IS(midi[0][0], 0xCF);
    IS(midi[0][1], 98);
    for (i = 80; i < 85; ++i) { /* switches: press and release */
        IS(rc5_midi(RC5_SWITCH(i), 2, midi, &size), 2);
        IS(size, 3);
        IS(midi[0][0], 0xB2);
        IS(midi[0][1], i);
        IS(midi[0][2], 127);
        IS(midi[1][0], 0xB2);
        IS(midi[1][1], i);
        IS(midi[1][2], 0);
    }
    for (i = 85; i < 88; ++i) { /* values: once, also at 127 and 0 */
        IS(rc5_midi(RC5_CC(i, 127), 0, midi, &size), 1);
        IS(midi[0][2], 127);
        IS(rc5_midi(RC5_CC(i, 0), 0, midi, &size), 1);
        IS(midi[0][1], i);
        IS(midi[0][2], 0);
    }

    /* Power-on sends nothing by itself; A loads what is shown. */
    rc5_init(&s, 0);
    IS(rc5_waiting(&s), 1);
    rc5_tick(&s, 1000000); /* never times out: there is nothing to go back to */
    IS(rc5_waiting(&s), 1);
    IS(rc5_press(&s, RC5_D, 0, 0), RC5_SWITCH(80)); /* the loop works before a memory is chosen */
    IS(rc5_waiting(&s), 1);
    IS(rc5_press(&s, RC5_A, 0, 0), RC5_PC(1));
    IS(rc5_waiting(&s), 0);
    rc5_init(&s, 0);
    IS(rc5_press(&s, RC5_B, 0, 0), RC5_PC(2));

    /* Up, down, tens, both ends. There is no memory 0 or 100. */
    rc5_init(&s, 0);
    IS(rc5_press(&s, RC5_A, 0, 0), RC5_PC(1));
    IS(rc5_press(&s, RC5_A, 0, 0), RC5_PC(99));
    IS(rc5_press(&s, RC5_B, 0, 0), RC5_PC(1));
    IS(rc5_press(&s, RC5_B, 1, 0), RC5_PC(11));
    IS(rc5_press(&s, RC5_A, 1, 0), RC5_PC(1));
    IS(rc5_press(&s, RC5_A, 1, 0), RC5_PC(90));
    IS(rc5_press(&s, RC5_B, 1, 0), RC5_PC(1));
    for (i = 1; i < 250; ++i) IS(rc5_press(&s, RC5_B, 0, 0), RC5_PC(i % 99 + 1));

    /* Browsing sends nothing until A, B goes back, and it times out. */
    rc5_init(&s, 0);
    rc5_press(&s, RC5_A, 0, 0);
    rc5_press(&s, RC5_B, 1, 0);
    IS(rc5_turn(&s, 1, -11, 100), 0);
    IS(s.shown, 99);
    IS(s.loaded, 11);
    IS(rc5_press(&s, RC5_B, 0, 0), 0);
    IS(s.shown, 11);
    rc5_turn(&s, 1, 3, 100);
    rc5_tick(&s, 100 + RC5_BROWSE_MS - 1);
    IS(s.shown, 14);
    rc5_tick(&s, 100 + RC5_BROWSE_MS);
    IS(s.shown, 11);
    rc5_turn(&s, 1, 3, 0xfffffff0u); /* the clock wraps */
    rc5_tick(&s, 5);
    IS(s.shown, 14);
    IS(rc5_press(&s, RC5_D, 0, 0), RC5_SWITCH(80)); /* play leaves browsing alone */
    IS(s.shown, 14);
    IS(rc5_press(&s, RC5_C, 0, 0), RC5_SWITCH(82)); /* and so does undo */
    IS(s.shown, 14);
    IS(rc5_press(&s, RC5_A, 1, 0), RC5_PC(14));
    IS(s.sent, RC5_SENT_MEMORY);

    /* The channel page: only play still sends. */
    s.settings = 1;
    for (i = 0; i < 20; ++i) IS(rc5_press(&s, RC5_B, 0, 0), 0);
    IS(s.channel, 15);
    for (i = 0; i < 20; ++i) IS(rc5_turn(&s, 1, -5, 0), 0);
    IS(s.channel, 0);
    IS(rc5_press(&s, RC5_C, 0, 0), 0);
    IS(rc5_press(&s, RC5_C, 1, 0), 0);
    IS(s.clearing, 0);
    IS(rc5_turn(&s, 2, 1, 0), 0);
    IS(rc5_pedal(&s, 9, 0), 0);
    IS(rc5_press(&s, RC5_D, 0, 0), RC5_SWITCH(80));
    s.settings = 0;

    /* Hold C asks; only a short press on A clears, and only once. */
    rc5_turn(&s, 1, 4, 0); /* browsing is dropped */
    IS(rc5_press(&s, RC5_C, 1, 100), 0);
    IS(s.clearing, 1);
    IS(s.shown, 14);
    IS(rc5_turn(&s, 1, 3, 100), 0);
    IS(s.shown, 14);
    IS(rc5_turn(&s, 2, 1, 100), 0);
    IS(rc5_pedal(&s, 90, 100), 0);
    IS(rc5_press(&s, RC5_C, 0, 100), 0);
    IS(rc5_press(&s, RC5_C, 1, 100), 0);
    IS(rc5_press(&s, RC5_A, 1, 100), 0);
    rc5_open_controls(&s);
    IS(s.controls, 0);
    IS(rc5_press(&s, RC5_D, 0, 100), RC5_SWITCH(80));
    IS(s.clearing, 1);
    IS(rc5_press(&s, RC5_A, 0, 100), RC5_SWITCH(81));
    IS(s.clearing, 0);
    IS(s.sent, RC5_SENT_CLEAR);
    IS(rc5_press(&s, RC5_A, 0, 100), RC5_PC(13)); /* a second press does not clear */
    rc5_press(&s, RC5_C, 1, 0);
    IS(rc5_press(&s, RC5_B, 0, 0), 0);
    IS(s.clearing, 0);
    IS(s.loaded, 13);
    rc5_press(&s, RC5_C, 1, 0);
    rc5_tick(&s, RC5_CLEAR_MS - 1);
    IS(s.clearing, 1);
    rc5_tick(&s, RC5_CLEAR_MS);
    IS(s.clearing, 0);

    /* Knobs and pedal. */
    IS(rc5_turn(&s, 2, 1, 0), RC5_CC(85, 65));
    IS(rc5_turn(&s, 2, -2, 0), RC5_CC(85, 63));
    IS(rc5_turn(&s, 3, 5, 0), RC5_CC(86, 69));
    for (i = 0; i < 40; ++i) rc5_turn(&s, 3, 5, 0);
    IS(s.value[RC5_V_RHYTHM], 127);
    IS(rc5_turn(&s, 3, 5, 0), 0);
    IS(rc5_turn(&s, 4, 5, 0), RC5_CC(87, 1)); /* patterns one at a time */
    for (i = 0; i < 100; ++i) rc5_turn(&s, 4, 5, 0);
    IS(s.value[RC5_V_PATTERN], RC5_PATTERN_MAX);
    for (i = 0; i < 100; ++i) rc5_turn(&s, 4, -5, 0);
    IS(s.value[RC5_V_PATTERN], 0);
    IS(rc5_turn(&s, 5, 1, 0), 0);
    IS(rc5_turn(&s, 0, 1, 0), 0);
    IS(rc5_pedal(&s, 90, 0), RC5_CC(85, 90));
    IS(rc5_pedal(&s, 90, 0), 0);
    IS(s.knob, RC5_V_LOOP + 1);
    IS(rc5_turn(&s, 2, 1, 0), RC5_CC(85, 91)); /* the knob goes on from the pedal */
    rc5_tick(&s, RC5_KNOB_MS);
    IS(s.knob, 0);
    rc5_press(&s, RC5_B, 0, 0); /* a memory brings its own values */
    IS(rc5_turn(&s, 2, 1, 0), RC5_CC(85, 65));

    /* The control screen: A + B opens it, C goes back. */
    IS(rc5_at_once(&s, RC5_A), 0);
    IS(rc5_at_once(&s, RC5_D), 1);
    rc5_turn(&s, 1, 7, 0);
    rc5_open_controls(&s);
    IS(s.controls, 1);
    IS(s.shown, s.loaded); /* browsing is dropped */
    IS(rc5_at_once(&s, RC5_A), 1);
    IS(rc5_at_once(&s, RC5_B), 1);
    IS(rc5_at_once(&s, RC5_C), 0);
    IS(rc5_press(&s, RC5_A, 0, 0), RC5_SWITCH(83));
    IS(rc5_press(&s, RC5_B, 0, 0), RC5_SWITCH(84));
    IS(rc5_press(&s, RC5_D, 0, 0), RC5_SWITCH(80));
    IS(rc5_turn(&s, 1, 3, 0), 0);
    IS(rc5_waiting(&s), 0);
    IS(rc5_turn(&s, 3, -1, 0), RC5_CC(86, 63));
    IS(s.knob, 0);
    s.settings = 1; /* the channel page works from here and comes back */
    IS(rc5_at_once(&s, RC5_A), 0);
    IS(rc5_press(&s, RC5_B, 0, 0), 0);
    IS(s.channel, 1);
    s.settings = 0;
    IS(rc5_press(&s, RC5_C, 0, 0), 0);
    IS(s.controls, 0);
    rc5_open_controls(&s);
    IS(rc5_press(&s, RC5_C, 1, 0), 0); /* held: back too, without the clear question */
    IS(s.controls, 0);
    IS(s.clearing, 0);

    puts(failed ? "FAILED" : "RC-5 logic: all passed");
    return failed;
}
