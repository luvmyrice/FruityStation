/* Host test of dlls/win32u/ps5_compose.h (runtime/win32u-see-through-windows.patch) */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef int INT, BOOL; typedef unsigned int UINT; typedef uint32_t UINT32; typedef unsigned char BYTE;
typedef struct { INT left, top, right, bottom; } RECT;
#define TRUE 1
#define FALSE 0
#include "ps5_compose.h"
enum { W = 40, H = 30 };
static UINT32 screen[W * H];
static UINT32 at(int x, int y) { return screen[y * W + x] & 0xffffff; }
static int near(UINT32 a, UINT32 b) { for (int s = 0; s < 24; s += 8) if (abs((int)((a >> s) & 255) - (int)((b >> s) & 255)) > 1) return 0; return 1; }
int main(void)
{
    /* the arithmetic against plain division */
    for (UINT f = 0; f < 256; f++) for (UINT c = 0; c < 256; c++) {
        UINT32 want = (c * f * 2 + 255) / 510;
        assert(ps5_scale(c * 0x01010101u, f) == want * 0x01010101u);
        assert(ps5_add(c * 0x01010101u, f * 0x01010101u) == (c + f > 255 ? 255 : c + f) * 0x01010101u);
    }
    RECT full = {0, 0, W, H}, main_at = {0, 0, W, H}, pop = {10, 5, 26, 15}, dirty = {0, 0, W, H};
    struct ps5_picture bottom = {.alpha = 255}, logo = {.alpha = 255};
    UINT32 *b = malloc(W * H * 4), l[16 * 10];
    for (int i = 0; i < W * H; i++) b[i] = 0x00204060;                        /* GDI leaves alpha 0 in a solid window */
    struct ps5_paint paint = {.bits = b, .width = W, .height = H};
    assert(ps5_picture_paint(&bottom, &paint, &dirty) && !bottom.blend && ps5_picture_covers(&bottom, &main_at, &full));
    for (int y = 0; y < 10; y++) for (int x = 0; x < 16; x++)                 /* clear, half red, solid green */
        l[y * 16 + x] = x < 5 ? 0 : x < 10 ? 0x80800000 : 0xff00ff00;
    struct ps5_paint lp = {.bits = l, .width = 16, .height = 10, .pixel_alpha = 1};
    assert(ps5_picture_paint(&logo, &lp, &dirty) && logo.blend && !ps5_picture_covers(&logo, &pop, &pop));
    ps5_picture_draw(screen, W, &bottom, &main_at, &full); ps5_picture_draw(screen, W, &logo, &pop, &full);
    assert(at(9, 5) == 0x204060 && at(12, 8) == 0x204060);                    /* was a black box */
    assert(near(at(17, 8), 0x902030) && at(22, 8) == 0x00ff00 && at(26, 8) == 0x204060 && at(22, 15) == 0x204060);
    logo.alpha = 128; ps5_picture_draw(screen, W, &bottom, &main_at, &full); ps5_picture_draw(screen, W, &logo, &pop, &full);
    assert(near(at(22, 8), 0x10a030) && at(12, 8) == 0x204060);               /* fading */
    logo.alpha = 0; assert(!ps5_picture_covers(&logo, &pop, &pop));
    ps5_picture_draw(screen, W, &bottom, &main_at, &full); ps5_picture_draw(screen, W, &logo, &pop, &full);
    assert(at(22, 8) == 0x204060);
    /* a color key, and a shaped window */
    struct ps5_picture k = {.alpha = 255}; UINT32 kb[8] = {0x123456, 0xff123456, 0x654321, 0, 0x123456, 1, 2, 3};
    struct ps5_paint kp = {.bits = kb, .width = 8, .height = 1, .has_key = 1, .key = 0x123456}; RECT ka = {0, 0, 8, 1};
    ps5_picture_paint(&k, &kp, &dirty); ps5_picture_draw(screen, W, &k, &ka, &full);
    assert(at(0, 0) == 0x204060 && at(1, 0) == 0x204060 && at(2, 0) == 0x654321 && at(3, 0) == 0);
    BYTE shape[4] = {0x0f}; kp.has_key = 0; kp.shape = shape; kp.shape_stride = 4;
    ps5_picture_draw(screen, W, &bottom, &main_at, &full); ps5_picture_paint(&k, &kp, &dirty); ps5_picture_draw(screen, W, &k, &ka, &full);
    assert(at(2, 0) == 0x204060 && at(4, 0) == 0x123456 && at(7, 0) == 3);
    /* resizing keeps what still fits; a partial paint touches only its part; off-screen parts are left out */
    UINT32 *b2 = malloc(50 * 20 * 4); for (int i = 0; i < 1000; i++) b2[i] = 0xaa;
    struct ps5_paint p2 = {.bits = b2, .width = 50, .height = 20}; RECT some = {45, 0, 60, 99};
    assert(ps5_picture_paint(&bottom, &p2, &some) && bottom.bits[0] == 0x204060 && bottom.bits[45] == 0xaa && bottom.bits[41] == 0);
    RECT off = {-45, -2, 5, 18}, part = {0, 0, W, H}; memset(screen, 0, sizeof(screen));
    ps5_picture_draw(screen, W, &bottom, &off, &part); assert(at(0, 0) == 0xaa && at(4, 17) == 0xaa && at(5, 0) == 0 && at(0, 18) == 0);
    /* the text pointer, an up-down arrow, an arrow and a plain line */
    static const char *const shapes[4][16] = {
        { "### ###", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "   #   ", "### ###" },
        { "    #    ", "   ###   ", "  #####  ", " ####### ", "    #    ", "    #    ", "    #    ", "    #    ", "    #    ", "    #    ", "    #    ", "    #    ", " ####### ", "  #####  ", "   ###   ", "    #    " },
        { "#      ", "##     ", "###    ", "####   ", "#####  ", "###### ", "#######", "#######", "#######", "###### ", "## ##  ", "#  ##  ", "    ## ", "    ## ", "     ##", "     ##" },
        { "###", "###", "###", "###", "###", "###", "###", "###", "###", "###", "###", "###", "###", "###", "###", "###" } };
    for (int k = 0; k < 4; k++) {
        static UINT32 im[32 * 32]; const int wide = (int)strlen(shapes[k][0]); RECT bx = {5, 6, 5 + wide, 22}; memset(im, 0, sizeof(im));
        for (int y = 0; y < 16; y++) for (int x = 0; x < wide; x++) if (shapes[k][y][x] == '#') im[(y + 6) * 32 + x + 5] = 0xffffffff;
        assert(ps5_text_pointer(im, 32, &bx) == (k == 0));
    }
    puts("ok"); return 0;
}
