"""Draw the RC-5 remote's screens on a PC, with the firmware's own drawing code and font.

  python tools/preview_rc5.py OUTPUT_FOLDER   (needs Pillow and a C compiler, $CC or cc)
"""
import os
import re
import subprocess
import sys
from pathlib import Path

from PIL import Image

SOURCE = Path(__file__).resolve().parents[1] / "apps/spp_and_le/examples/trans_data"
HEAD = """#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef uint8_t u8; typedef uint16_t u16;
#define BIT(n) (1u << (n))
#define MD400_LCD_HEIGHT 176
#define MD400_LCD_HW_SPI_ENABLE 1
static u8 md400_lcd_font_mixed_case; static u16 screen[320 * 176]; static int outside, bad;
static void md400_lcd_fill_rect(int x, int y, int w, int h, u16 c)
{ int i, j; if (w < 1 || h < 1) outside++; for (j = y; j < y + h; ++j) for (i = x; i < x + w; ++i)
  if (i < 0 || i > 319 || j < 0 || j > 175) outside++; else screen[j * 320 + i] = c; }
static const u8 *md400_lcd_font5x7(char ch);
static void md400_lcd_blit_glyph(u16 x, u16 y, char ch, u8 scale, u16 fg, u16 bg)
{ const u8 *r = md400_lcd_font5x7(ch); int i, j; for (j = 0; j < 7; ++j) for (i = 0; i < 5; ++i)
  md400_lcd_fill_rect(x + i * scale, y + j * scale, scale, scale, r[j] & BIT(4 - i) ? fg : bg); }
"""
MAIN = r"""
#define R5_FILL md400_lcd_fill_rect
#define R5_TEXT md400_daw_draw_text
#include "md400_rc5_view.h"
static rc5_view_t v; static rc5_drawn_t d;
static void show(const char *file)
{
    static rc5_drawn_t fresh; static u16 kept[320 * 176]; int i; FILE *f;
    rc5_paint(&d, &v);
    /* Updating in place must look the same as a full repaint. */
    memcpy(kept, screen, sizeof(screen)); memset(screen, 0x55, sizeof(screen)); memset(&fresh, 0, sizeof(fresh));
    rc5_paint(&fresh, &v);
    if (memcmp(kept, screen, sizeof(screen))) { printf("%s: partial repaint differs\n", file); bad = 1; }
    memcpy(screen, kept, sizeof(screen));
    if (!*file) return;
    f = fopen(file, "wb"); fprintf(f, "P6 320 176 255\n");
    for (i = 0; i < 320 * 176; ++i) { u16 c = screen[i];
        fputc((c >> 11) * 255 / 31, f); fputc(((c >> 5) & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f); }
    fclose(f);
}
int main(void)
{
    int i, k, tempos = 0; uint32_t t = 0;
    memset(screen, 0x55, sizeof(screen));
#define TAP(n) (rc5_down(&v.s, n, t), rc5_up(&v.s, n, t))
#define PAIR(a, b) (rc5_down(&v.s, a, t), rc5_down(&v.s, b, t), rc5_up(&v.s, a, t), rc5_up(&v.s, b, t))
#define HOLD(n) (rc5_down(&v.s, n, t), t += 200, rc5_wait(&v.s, t), t += 900, rc5_wait(&v.s, t), rc5_up(&v.s, n, t))
    rc5_init(&v.s); v.dots = 3;
    show("screen-start.ppm");
    HOLD(RC5_B); show("clear-unknown.ppm"); TAP(RC5_B);
    PAIR(RC5_A, RC5_B); show("first.ppm");
    rc5_load(&v.s, 26); PAIR(RC5_A, RC5_B); show("screen-memory.ppm");
    TAP(RC5_A); show("screen-play.ppm");
    TAP(RC5_B); show("stop.ppm");
    TAP(RC5_D); show("undo.ppm");
    rc5_turn(&v.s, 1, 15, t); show("screen-browse.ppm");
    v.leaving = 1; show("leaving.ppm"); v.leaving = 0;
    HOLD(RC5_C); show("browse-rhythm.ppm");
    TAP(RC5_B); HOLD(RC5_B); show("screen-clear.ppm");
    TAP(RC5_A); show("cleared.ppm");
    v.s.failed = 1; show("not-saved.ppm"); v.s.failed = 0;
    rc5_turn(&v.s, 2, 21, t); show("screen-level.ppm");
    rc5_turn(&v.s, 4, 1, t); show("pattern.ppm");
    rc5_open_setup(&v.s); show("screen-setup.ppm");
    TAP(RC5_B); show("setup-hold.ppm");
    for (i = 0; i < 9; ++i) rc5_turn(&v.s, 4, 1, t);
    show("screen-setup-hold.ppm");
    TAP(RC5_C); show("setup-pairs.ppm");
    for (i = 0; i < 9; ++i) rc5_turn(&v.s, 3, 1, t);
    rc5_turn(&v.s, 4, 1, t); show("setup-pairs-changed.ppm");
    TAP(RC5_D); show("setup-knobs.ppm");
    TAP(RC5_D); show("screen-setup-cc.ppm");
    TAP(RC5_D); show("setup-cc84.ppm");
    v.s.set[RC5_S_CC + 7] = RC5_F_FILL; v.s.set[RC5_S_CC + 6] = RC5_F_REVERSE; show("setup-cc84-changed.ppm");
    TAP(RC5_D); show("setup-knobs-no-cc.ppm");
    v.s.set[2 * RC5_D] = RC5_F_FILL; v.s.set[2 * RC5_A] = RC5_F_REVERSE; v.s.set[2 * RC5_C] = RC5_F_KIT; TAP(RC5_A); show("setup-new.ppm");
    v.s.setup = 0; TAP(RC5_D); show("fill.ppm"); TAP(RC5_C); show("no-cc.ppm");
    rc5_turn(&v.s, 4, 1, t); show("knob-no-cc.ppm"); rc5_tick(&v.s, t + 3000);
    for (i = 0; i < 30; ++i) { /* every name fits */
        static const u8 page_of[2] = {RC5_PAGE_CC_80, RC5_PAGE_PRESS}; int n, f = 0, q;
        static char name[32];
        rc5_open_setup(&v.s);
        for (n = 0; n < 4; ++n) { for (q = 1; q < RC5_FUNCTIONS; ++q) if (q == i * 4 + n + 1) break;
            f = q < RC5_FUNCTIONS ? rc5_listed((u8)q) : RC5_FUNCTIONS; if (f < RC5_FUNCTIONS && !rc5_fits(RC5_S_CC, (u8)f)) f = RC5_FUNCTIONS;
            v.s.set[RC5_S_CC + n] = f < RC5_FUNCTIONS ? (u8)f : 0; v.s.set[2 * n] = f < RC5_FUNCTIONS && rc5_fits(0, (u8)f) ? (u8)f : 0; }
        if (!v.s.set[RC5_S_CC]) break;
        for (n = 0; n < 2; ++n) { v.s.page = page_of[n]; sprintf(name, "all-%02d-%d.ppm", i, n); show(name); }
        v.s.setup = 0;
        for (n = 0; n < 4; ++n) { v.s.phase[n] = RC5_IDLE; if (v.s.set[2 * n] > RC5_F_CLEAR && v.s.set[2 * n] != RC5_F_TAP) for (q = 0; q < 8; ++q) {
            v.s.sent = v.s.set[2 * n]; v.s.value[v.s.sent] = (u8)q; sprintf(name, "opt-%02d-%d.ppm", v.s.sent, q);
            show(q <= rc5_kind(v.s.sent)->top && rc5_kind(v.s.sent)->kind == RC5_CHOICE ? name : ""); } }
        for (n = 0; n < 4; ++n) if (rc5_kind(v.s.set[RC5_S_CC + n])->kind == RC5_LEVEL) { v.s.knob = v.s.set[RC5_S_CC + n]; v.s.value[v.s.knob] = 5; show(""); v.s.knob = 0; }
    }
    { rc5_t kept; kept = v.s; rc5_init(&v.s); v.s.loaded = v.s.shown = kept.loaded; v.s.set[RC5_S_CHANNEL] = 1; }
    rc5_open_setup(&v.s); TAP(RC5_D); show("");
    v.leaving = 1; show("setup-leaving.ppm"); v.leaving = 0;
    v.s.setup = 0;
    v.s.set[2 * RC5_C + RC5_S_HOLD] = RC5_F_TAP;
    rc5_open_setup(&v.s); TAP(RC5_B); show("setup-hold-tempo.ppm"); v.s.setup = 0;
    HOLD(RC5_C); show("tempo-open.ppm");
    for (i = 0; i < 5; ++i) { t += 500; TAP(RC5_C); show(i ? "screen-tempo.ppm" : "tempo-first.ppm"); }
    for (i = 0; i < 5; ++i) { t += 690; TAP(RC5_C); show("tempo-87.ppm"); }
    v.leaving = 1; show("tempo-leaving.ppm"); v.leaving = 0;
    TAP(RC5_D); show("tempo-closed.ppm");
    v.dots = 1; v.red = 1;
    rc5_open_setup(&v.s); show(""); /* assignments only ever change in the setup menu */
    v.s.set[0] = RC5_F_UNDO; v.s.set[1] = RC5_F_CLEAR; v.s.set[2] = RC5_F_UP_10; v.s.set[3] = RC5_F_DOWN_10;
    v.s.set[4] = RC5_F_RHYTHM; v.s.set[5] = RC5_F_OFF; v.s.set[6] = RC5_F_TAP; v.s.set[7] = RC5_F_START;
    v.s.set[8] = RC5_F_RHYTHM; v.s.set[9] = RC5_F_OFF;
    v.s.setup = 0; show("other-setup.ppm");
    /* every order of states, checked but not kept */
    rc5_open_setup(&v.s); show(""); v.s.set[2 * RC5_D + RC5_S_HOLD] = RC5_F_TAP; v.s.setup = 0;
    for (i = 0; i < 8000; ++i) {
        k = (i * 7919 + i / 13) % 11;
        t += (uint32_t)(i % 7 * 40);
        if (k < 4) rc5_down(&v.s, (uint8_t)k, t);
        else if (k < 7) rc5_up(&v.s, (uint8_t)(i % 4), t);
        else if (k < 9) rc5_turn(&v.s, (uint8_t)(i % 4 + 1), k == 7 ? 3 : -4, t);
        else if (k == 9) { if (v.s.setup) v.s.setup = 0; else if (i % 3 == 0) rc5_open_setup(&v.s); }
        else { v.leaving ^= 1; v.dots = (uint8_t)(i % 4); v.red = (uint8_t)(i / 5 % 2); if (!(i % 50)) {
            uint8_t kept[RC5_SETTINGS]; /* assignments only ever change in the setup menu */
            memcpy(kept, v.s.set, sizeof(kept)); rc5_init(&v.s); memcpy(v.s.set, kept, sizeof(kept)); } }
        if (i % 9 == 0) rc5_pedal(&v.s, (uint8_t)(i % 128), t);
        rc5_wait(&v.s, t);
        if (i % 5 == 0) rc5_tick(&v.s, t);
        if (!rc5_valid(v.s.set)) { printf("invalid setup\n"); bad = 1; }
        tempos += v.s.tempo && v.s.bpm;
        show("");
    }
    if (!tempos) { printf("the tempo page was never seen\n"); bad = 1; }
    if (outside) printf("%d pixels outside the screen\n", outside);
    return bad || outside;
}
"""


def function(text, name):
    start = re.search(r"^static [^\n;]*\b" + name + r"\([^;{]*\)\s*\{", text, re.M).start()
    return text[start:text.index("\n}\n", start) + 3]


def main():
    out = Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    text = (SOURCE / "md400_display.c").read_text(encoding="utf-8")
    parts = [function(text, n) for n in ("md400_lcd_font5x7", "md400_daw_draw_descender", "md400_daw_draw_text")]
    (out / "preview.c").write_text(HEAD + "\n".join(parts) + MAIN, encoding="utf-8")
    exe = out / "preview.exe"
    subprocess.run([os.environ.get("CC", "cc"), "-Wall", f"-I{SOURCE}", "preview.c", "-o", str(exe)], cwd=out, check=True)
    subprocess.run([str(exe)], cwd=out, check=True)
    for ppm in sorted(out.glob("*.ppm")):
        Image.open(ppm).save(ppm.with_suffix(".png"), optimize=True)
        ppm.unlink()


if __name__ == "__main__":
    main()
