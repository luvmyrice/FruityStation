/* Host test of native/fruity_menu.h (part of app/fixed-profile.patch). Give a folder to save pictures. */
#include "fruity_menu.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static FruityMenu m; static uint64_t ms = 5000; static uint32_t f[1920 * 1080];
static int step(uint32_t held, float y) { ms += 16; return fruity_menu_step(&m, held, y, 1, 0, ms); }
static int tap(uint32_t b) { int r = step(b, 0); return r ? r : step(0, 0); }
static void save(const char *dir, const char *name)
{
    char path[300]; FILE *o; for (int i = 0; i < 1920 * 1080; i++) f[i] = 0xff5a6b78;
    fruity_menu_over(&m, (uint8_t *)f, 1920, 1080, 7680); if (!dir) return;
    snprintf(path, sizeof(path), "%s/%s.ppm", dir, name); o = fopen(path, "wb"); fprintf(o, "P6 1920 1080 255\n");
    for (int i = 0; i < 1920 * 1080; i++) { fputc(f[i] >> 16 & 255, o); fputc(f[i] >> 8 & 255, o); fputc(f[i] & 255, o); } fclose(o);
}
int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : 0;
    /* every line fits its column and has letters the fonts hold */
    const MenuRow *all[] = { menu_controls, menu_tips, menu_save, menu_keys, menu_close };
    for (int a = 0; a < 5; a++) for (const MenuRow *r = all[a]; r->left || r->right; r++) {
        const int first = all[a][0].left != 0, names = first ? 190 : 0;
        for (const char *s = r->left ? r->left : ""; *s; s++) assert(*s > 31 && *s < 127);
        for (const char *s = r->right ? r->right : ""; *s; s++) assert(*s > 31 && *s < 127);
        if (r->left && r->right) assert(text_width(&menu_label, r->left, (int)strlen(r->left)) < names - 8);
        if (r->right && MENU_SIDE + 44 + names + text_width(&menu_body, r->right, (int)strlen(r->right)) > MENU_W - 24) { fprintf(stderr, "too long: %s\n", r->right); assert(0); }
    }
    fruity_menu_show(&m, 1); save(dir, "welcome"); assert(m.open && m.drawn);
    assert(tap(FRUITY_CROSS) == MENU_DO_NOTHING && !m.open);                               /* one press starts */
    assert(tap(FRUITY_CROSS) == 0 && !m.open);
    ms += 16; assert(fruity_menu_step(&m, FRUITY_TOUCHPAD, 0, 2, 0, ms) == 0 && !m.open); step(0, 0);  /* two fingers: the keyboard */
    tap(FRUITY_TOUCHPAD); assert(m.open && !m.welcome); tap(FRUITY_TOUCHPAD); assert(!m.open);
    tap(FRUITY_TOUCHPAD); tap(FRUITY_DOWN); assert(m.pick == MENU_SAVE); save(dir, "save"); assert(tap(FRUITY_CROSS) == MENU_DO_SAVE && !m.open);
    tap(FRUITY_TOUCHPAD); step(0, 1); step(0, 1); step(0, 0); step(0, 1); assert(m.pick == MENU_KEYBOARD); step(0, 0); save(dir, "keyboard"); assert(tap(FRUITY_CROSS) == MENU_DO_KEYBOARD);
    tap(FRUITY_TOUCHPAD); tap(FRUITY_UP); assert(m.pick == MENU_CLOSE); assert(step(FRUITY_CROSS, 0) == 0 && m.open); assert(step(0, 0) == MENU_DO_CLOSE && !m.open);
    tap(FRUITY_TOUCHPAD); tap(FRUITY_UP); int r = 0, n = 0; while (!(r = step(FRUITY_CROSS, 0)) && n++ < 400) if (n == 100) save(dir, "close");
    assert(r == MENU_DO_LEAVE && n > 180 && n < 192 && !m.open); step(0, 0);
    tap(FRUITY_TOUCHPAD); tap(FRUITY_UP); step(FRUITY_CROSS, 0); step(FRUITY_CROSS | FRUITY_CIRCLE, 0); assert(!m.open && step(0, 0) == 0);  /* Circle stops a hold */
    tap(FRUITY_TOUCHPAD); tap(FRUITY_UP); tap(FRUITY_UP); assert(m.pick == MENU_TIPS && tap(FRUITY_CROSS) == 0 && m.open); save(dir, "tips");
    clock_t t = clock(); save(0, 0); fprintf(stderr, "menu over a frame %.1f ms\n", (clock() - t) * 1e3 / CLOCKS_PER_SEC);
    m.drawn = 0; t = clock(); fruity_menu_draw(&m); fprintf(stderr, "new page %.1f ms\n", (clock() - t) * 1e3 / CLOCKS_PER_SEC);
    static uint32_t tiny[64 * 64]; fruity_menu_over(&m, (uint8_t *)tiny, 64, 64, 256);
    puts("ok"); return 0;
}
