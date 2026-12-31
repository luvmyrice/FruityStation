/* The PS5 keyboard's text: read from the box, then replaced, erased, kept or left alone (native/fruity_text.h). */
#include <assert.h>
#include <stdio.h>
#include "fruity_text.h"
uint16_t pw_osk_character_vk(char c, int *shift)   /* letters are enough here; src/pw_osk.c has them all */
{ *shift = c >= 'A' && c <= 'Z'; return c >= 'a' && c <= 'z' ? c - 32 : *shift || c == ' ' ? c : 0; }
static FruityText t; static FruityTextShare share; static char log_[2000];
static void run(uint64_t *ms, int until_ready)
{
    for (int guard = 0; guard < 2000; guard++) {
        FruityTextKey k[6]; int down[256] = {0}, n;
        if (until_ready ? fruity_text_ready(&t, &share, *ms, &(int){0}) : t.state == FT_IDLE) return;
        n = fruity_text_keys(&t, k); assert(n <= 6);
        for (int i = 0; i < n; i++) {
            if (!k[i].down) { assert(!down[k[i].vk]); continue; }   /* never up in the tick it went down */
            down[k[i].vk] = 1; sprintf(log_ + strlen(log_), k[i].vk == FT_VK_PACKET ? "u%x " : "%x ", k[i].vk == FT_VK_PACKET ? k[i].character : k[i].vk);
        }
        *ms += 16;
    }
    assert(!"stuck");
}
static void box(uint64_t *ms, int selects, const uint16_t *there, const uint16_t *typed, const char *shown, const char *keys)
{
    char was[300] = ""; int n = 0;
    fruity_text_begin(&t, &share, selects); log_[0] = 0;
    if (there) { while (there[n]) n++; memcpy(share.text, there, n * 2 + 2); share.size = n; share.got = 1; }
    run(ms, 1); assert(!share.want && !strcmp(log_, !selects ? "" : there ? "23 10 24 " : "23 10 24 11 43 "));
    for (n = 0; t.was[n]; n++) was[n] = (char)t.was[n];
    assert(!strcmp(was, shown)); log_[0] = 0;
    fruity_text_done(&t, typed); run(ms, 0); if (strcmp(log_, keys)) { printf("%s\n", log_); assert(0); }
}
int main(void)
{
    static uint16_t many[301]; uint64_t ms = 5000; for (int i = 0; i < 300; i++) many[i] = 'a';
    box(&ms, 1, u"kick", u"Aab", "kick", "23 10 24 10 41 41 42 d ");
    box(&ms, 1, u"kick", u"kick", "kick", "d ");                    /* nothing changed: only Enter */
    box(&ms, 1, u"kick", u"", "kick", "23 10 24 2e d ");            /* erased */
    box(&ms, 1, u"kick", NULL, "kick", "23 ");                      /* cancelled */
    box(&ms, 1, NULL, u"a\u00e9\u00e9", "", "23 10 24 41 ue9 ue9 d ");   /* a password, or an empty box */
    box(&ms, 1, NULL, u"", "", "23 10 24 2e d ");                  /* could not be read: Done on an empty keyboard still erases */
    box(&ms, 1, NULL, NULL, "", "23 ");
    box(&ms, 0, NULL, u"", "", "");
    box(&ms, 1, many, u"a", "", "23 41 d ");                        /* too long to show: added to, never replaced */
    box(&ms, 1, u"a\nb", u"a", "", "23 41 d ");
    box(&ms, 0, NULL, u"a", "", "41 d ");                           /* no text box known: types, as before */
    puts("ok"); return 0;
}
