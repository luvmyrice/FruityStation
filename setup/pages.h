/* Made by bake_pages.py. */
enum { PAGE_HOME, PAGE_DOWNLOAD, PAGE_CHECK, PAGE_NOUSB, PAGE_READY, PAGE_UNTESTED, PAGE_REFUSED, PAGE_NETERROR, PAGE_FULL, PAGE_DONE, PAGE_UNFINISHED, PAGES };
enum { BUTTON_X = 110, BUTTON_Y = 590, BUTTON_STEP = 92, BUTTON_W = 640, BUTTON_H = 72 };
static const struct { const unsigned short *name; int buttons; } pages[PAGES] = {
    { L"home", 3 },
    { L"download", 1 },
    { L"check", 0 },
    { L"nousb", 2 },
    { L"ready", 2 },
    { L"untested", 2 },
    { L"refused", 1 },
    { L"neterror", 2 },
    { L"full", 2 },
    { L"done", 1 },
    { L"unfinished", 2 },
};
static const unsigned char glyph_width[95] = { 8, 9, 15, 19, 19, 30, 20, 9, 11, 11, 16, 20, 9, 14, 9, 11, 19, 12, 18, 19, 20, 19, 19, 17, 19, 19, 9, 9, 20, 20, 20, 16, 29, 21, 20, 22, 22, 18, 18, 22, 22, 8, 17, 21, 17, 27, 23, 23, 19, 23, 19, 19, 20, 22, 21, 30, 21, 21, 19, 11, 11, 11, 14, 14, 10, 17, 19, 17, 19, 18, 11, 19, 18, 8, 8, 17, 8, 27, 18, 18, 19, 19, 12, 16, 10, 18, 17, 25, 17, 17, 17, 13, 10, 13, 20 };
#if 0
#endif
