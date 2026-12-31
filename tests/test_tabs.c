/* SPDX-License-Identifier: GPL-3.0-only
 * Host test: tabs.c draws into a character framebuffer. Each test runs in
 * its own process, so a crash fails that test only.
 *     test_tabs          run the tests
 *     test_tabs show     print a normal row and a cramped one */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include "tabs.h"

#ifndef TABS_PAD_Y                      /* PrismRTG's original tabs.h */
#define TABS_PAD_Y 4
#endif

#define W 300
#define H 40
static char fb[H][W + 1];
static int outside;                     /* pixels drawn right of the limit */
static int limit = W;
static UWORD pens[12] = { 0, 0, 'T', '/', '#', 0, 0, '.', 'H' };
static struct DrawInfo di = { pens };
static struct TextFont small = { 8, 8, 6 }, big = { 16, 16, 12 };
static struct RastPort rport;
static struct Screen scr;
static struct Window win = { &rport, &scr, NULL };

static void px(struct RastPort *rp, int x, int y, int bit)
{
    if (!(rp->LinePtrn >> (15 - bit % 16) & 1)) return;
    if (x >= limit) outside++;
    if (x >= 0 && x < W && y >= 0 && y < H) fb[y][x] = rp->FgPen;
}
void SetFont(struct RastPort *rp, struct TextFont *f)
{ rp->Font = f; rp->TxHeight = f->tf_YSize; rp->TxBaseline = f->tf_Baseline; }
void SetAPen(struct RastPort *rp, ULONG p) { rp->FgPen = p; }
void SetDrMd(struct RastPort *rp, ULONG m) { rp->DrawMode = m; }
void Move(struct RastPort *rp, WORD x, WORD y) { rp->cp_x = x; rp->cp_y = y; }
void Draw(struct RastPort *rp, WORD x, WORD y)
{
    int dx = x - rp->cp_x, dy = y - rp->cp_y, i;
    int n = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    for (i = 0; i <= n; i++)
        px(rp, rp->cp_x + (n ? dx * i / n : 0), rp->cp_y + (n ? dy * i / n : 0), i);
    Move(rp, x, y);
}
void RectFill(struct RastPort *rp, WORD x0, WORD y0, WORD x1, WORD y1)
{
    struct RastPort solid = *rp;
    int x, y;
    solid.LinePtrn = 0xFFFF;
    for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) px(&solid, x, y, 0);
}
void Text(struct RastPort *rp, STRPTR s, ULONG n)
{
    struct RastPort solid = *rp;
    ULONG i; int x, y;
    solid.LinePtrn = 0xFFFF;
    for (i = 0; i < n; i++, rp->cp_x += rp->Font->tf_XSize)
        for (y = 0; y < rp->TxHeight; y++) for (x = 1; x < rp->Font->tf_XSize - 1; x++) {
            solid.FgPen = s[i];
            px(&solid, rp->cp_x + x, rp->cp_y - rp->TxBaseline + y, 0);
        }
}
WORD TextLength(struct RastPort *rp, STRPTR s, ULONG n) { (void)s; return n * rp->Font->tf_XSize; }
ULONG TextFit(struct RastPort *rp, STRPTR s, ULONG n, struct TextExtent *te,
              struct TextExtent *c, LONG dir, ULONG w, ULONG h)
{
    ULONG fit = w / rp->Font->tf_XSize;
    (void)s; (void)te; (void)c; (void)dir;
    return h < rp->TxHeight ? 0 : fit < n ? fit : n;
}
struct DrawInfo *GetScreenDrawInfo(struct Screen *s) { (void)s; return &di; }
void FreeScreenDrawInfo(struct Screen *s, struct DrawInfo *d) { (void)s; (void)d; }
UWORD AddGList(struct Window *w, struct Gadget *g, ULONG pos, LONG n, APTR r)
{ (void)pos; (void)n; (void)r; w->FirstGadget = g; return 0; }
UWORD RemoveGList(struct Window *w, struct Gadget *g, LONG n)
{ (void)g; (void)n; w->FirstGadget = NULL; return 0; }

static const char *labels[] = { "Modes", "Screens", "Board", "Other" };
static struct Tabs t;

static void reset(void)
{
    int y;
    for (y = 0; y < H; y++) { memset(fb[y], ' ', W); fb[y][W] = 0; }
    memset(&t, 0, sizeof(t));
    memset(&rport, 0, sizeof(rport));
    rport.LinePtrn = 0xFFFF;
    SetFont(&rport, &small);
}
static void show(void)
{
    int y;
    for (y = 0; y < 22; y++) puts(fb[y]);
}

#define CHECK(c) do { if (!(c)) { printf("  line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int test_normal(void)
{
    int i;
    tabs_init(&t, &rport, labels, 4, 100, 4, 2, 280);
    CHECK(t.h == 8 + 2 * TABS_PAD_Y);
    CHECK(tabs_hit(&t, 99) == -1 && tabs_hit(&t, 100) == 0);
    CHECK(tabs_hit(&t, 103) == 3 && tabs_hit(&t, 104) == -1);
    limit = 4 + 280;
    tabs_draw(&t, &win);
    CHECK(!outside);
    for (i = 0; i < 4; i++) CHECK(t.gad[i].LeftEdge + t.gad[i].Width <= limit);
    tabs_add(&t, &win);
    CHECK(win.FirstGadget == t.gad);
    tabs_remove(&t, &win);
    CHECK(!win.FirstGadget);
    return 0;
}
static int test_no_tabs(void)           /* bug 1 */
{
    tabs_init(&t, &rport, labels, 0, 100, 4, 2, 200);
    tabs_draw(&t, &win);
    CHECK(tabs_hit(&t, 100) == -1);
    return 0;
}
static int test_too_narrow(void)        /* bug 2 */
{
    WORD w;
    int i;
    for (w = 40; w < 256; w++) {
        reset();
        limit = 4 + w;
        tabs_init(&t, &rport, labels, 4, 100, 4, 2, w);
        tabs_draw(&t, &win);
        CHECK(!outside);
        for (i = 0; i < 4; i++) {
            CHECK(t.gad[i].Width > 0);
            CHECK(t.gad[i].LeftEdge + t.gad[i].Width <= limit);
        }
    }
    return 0;
}
static int test_bad_active(void)        /* bug 3 */
{
    t.active = -5;
    tabs_init(&t, &rport, labels, 4, 100, 4, 2, 280);
    CHECK(t.active == 0);
    t.active = 2;
    tabs_init(&t, &rport, labels, 4, 100, 4, 2, 280);
    CHECK(t.active == 2);
    return 0;
}
static int test_state_kept(void)        /* bug 4 */
{
    rport.FgPen = 3; rport.DrawMode = 2;
    Move(&rport, 50, 30);
    tabs_init(&t, &rport, labels, 4, 100, 4, 2, 280);
    tabs_draw(&t, &win);
    CHECK(rport.FgPen == 3 && rport.DrawMode == 2);
    CHECK(rport.cp_x == 50 && rport.cp_y == 30);
    return 0;
}
static int test_state_ignored(void)     /* bug 5 */
{
    static char want[H][W + 1];
    tabs_init(&t, &rport, labels, 4, 100, 4, 2, 280);
    tabs_draw(&t, &win);
    memcpy(want, fb, sizeof(fb));
    reset();
    tabs_init(&t, &rport, labels, 4, 100, 4, 2, 280);
    SetFont(&rport, &big);
    rport.LinePtrn = 0xF0F0;
    tabs_draw(&t, &win);
    CHECK(!memcmp(want, fb, sizeof(fb)));
    return 0;
}

static const struct { const char *name; int (*fn)(void); } tests[] = {
    { "a normal row", test_normal },
    { "no tabs at all", test_no_tabs },
    { "labels wider than the row", test_too_narrow },
    { "active out of range", test_bad_active },
    { "the window's RastPort is kept", test_state_kept },
    { "the program's font and line pattern are ignored", test_state_ignored },
};

int main(int argc, char **argv)
{
    unsigned i, bad = 0;

    if (argc > 1 && !strcmp(argv[1], "show")) {
        reset(); tabs_init(&t, &rport, labels, 4, 100, 4, 2, 280); tabs_draw(&t, &win); show();
        reset(); tabs_init(&t, &rport, labels, 4, 100, 4, 2, 150); tabs_draw(&t, &win); show();
        return 0;
    }
    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        int st = 0;
        pid_t p;
        fflush(stdout);
        if (!(p = fork())) { int rc; reset(); rc = tests[i].fn(); fflush(stdout); _exit(rc); }
        waitpid(p, &st, 0);
        if (WIFSIGNALED(st)) printf("  killed: %s\n", strsignal(WTERMSIG(st)));
        printf("%s %s\n", st ? "FAIL" : "ok  ", tests[i].name);
        bad += st != 0;
    }
    return bad != 0;
}
