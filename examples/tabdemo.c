/* SPDX-License-Identifier: GPL-3.0-only
 *
 * GadToolsTabs example: two tabs, each with its own GadTools gadgets.
 * The page's gadgets are freed and rebuilt at every switch. */
#include <string.h>
#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/gadtools.h>
#include "tabs.h"

#define GAD_TAB0  100                   /* tabs use 100, 101, ... */
#define GAD_HELLO 1
#define GAD_CHECK 2

struct Library *GadToolsBase;
struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;

static const char *labels[] = { "General", "Advanced" };
static struct Tabs tabs;                /* static: must start zeroed */
static struct Window *win;
static struct Screen *scr;
static APTR vi;
static struct Gadget *glist;            /* the current page only */
static BOOL checked;                    /* values live outside the gadgets */

static BOOL add_page(void)
{
    struct NewGadget ng;
    struct Gadget *gad;

    if (!(gad = CreateContext(&glist)))
        return FALSE;
    memset(&ng, 0, sizeof(ng));
    ng.ng_VisualInfo = vi;
    ng.ng_TextAttr   = scr->Font;
    ng.ng_LeftEdge   = win->BorderLeft + 12;
    ng.ng_TopEdge    = tabs.y + tabs.h + 8;
    ng.ng_Height     = scr->Font->ta_YSize + 6;

    switch (tabs.active) {
    case 0:
        ng.ng_Width = 120;
        ng.ng_GadgetText = (STRPTR)"Hello";
        ng.ng_GadgetID = GAD_HELLO;
        ng.ng_Flags = PLACETEXT_IN;
        gad = CreateGadget(BUTTON_KIND, gad, &ng, TAG_END);
        break;
    case 1:
        ng.ng_Width = 26;
        ng.ng_GadgetText = (STRPTR)"Enable";
        ng.ng_GadgetID = GAD_CHECK;
        ng.ng_Flags = PLACETEXT_RIGHT;
        gad = CreateGadget(CHECKBOX_KIND, gad, &ng,
                           GTCB_Checked, checked, TAG_END);
        break;
    }
    if (!gad) {
        FreeGadgets(glist);
        glist = NULL;
        return FALSE;
    }
    AddGList(win, glist, ~0, -1, NULL);
    RefreshGList(glist, win, NULL, -1);
    GT_RefreshWindow(win, NULL);
    return TRUE;
}

static void remove_page(void)
{
    if (glist) {
        RemoveGList(win, glist, -1);    /* before FreeGadgets */
        FreeGadgets(glist);
        glist = NULL;
    }
}

static void switch_page(int page)
{
    remove_page();
    EraseRect(win->RPort, win->BorderLeft, tabs.y + tabs.h,
              win->Width - win->BorderRight - 1,
              win->Height - win->BorderBottom - 1);
    tabs.active = page;
    add_page();
    tabs_draw(&tabs, win);
}

static void event_loop(void)
{
    struct IntuiMessage *im;
    BOOL done = FALSE;

    while (!done) {
        int newpage = -1;

        WaitPort(win->UserPort);
        while ((im = GT_GetIMsg(win->UserPort))) {
            ULONG cls = im->Class;
            UWORD code = im->Code;
            struct Gadget *gad = (struct Gadget *)im->IAddress;
            UWORD id = cls == IDCMP_GADGETUP ? gad->GadgetID : 0;

            GT_ReplyIMsg(im);
            switch (cls) {
            case IDCMP_CLOSEWINDOW:
                done = TRUE;
                break;
            case IDCMP_REFRESHWINDOW:
                GT_BeginRefresh(win);
                tabs_draw(&tabs, win);
                GT_EndRefresh(win, TRUE);
                break;
            case IDCMP_GADGETUP:
                if (tabs_hit(&tabs, id) >= 0)
                    newpage = tabs_hit(&tabs, id);
                else if (id == GAD_CHECK)
                    checked = code != 0;
                else if (id == GAD_HELLO)
                    DisplayBeep(scr);
                break;
            }
        }
        /* only now: queued messages may still point at the old gadgets */
        if (!done && newpage >= 0 && newpage != tabs.active)
            switch_page(newpage);
    }
}

int main(void)
{
    struct TextFont *font = NULL;
    struct RastPort mrp;                /* measures before the window is open */
    WORD width;
    int rc = 20;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    GadToolsBase = OpenLibrary((STRPTR)"gadtools.library", 37);
    if (!IntuitionBase || !GfxBase || !GadToolsBase) goto out;
    if (!(scr = LockPubScreen(NULL))) goto out;
    if (!(vi = GetVisualInfo(scr, TAG_END))) goto out;
    if (!(font = OpenFont(scr->Font))) goto out;

    InitRastPort(&mrp);
    SetFont(&mrp, font);
    width = tabs_min_width(&mrp, labels, 2);
    if (width < 292) width = 292;

    win = OpenWindowTags(NULL,
        WA_Title, (ULONG)"Tabs",
        WA_InnerWidth, width + 8,
        WA_InnerHeight, 2 + font->tf_YSize + 2 * TABS_PAD_Y + 4 * font->tf_YSize + 28,
        WA_Flags, WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET |
                  WFLG_ACTIVATE | WFLG_SMART_REFRESH,
        WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_REFRESHWINDOW |
                  BUTTONIDCMP | CHECKBOXIDCMP,
        WA_PubScreen, (ULONG)scr,
        TAG_END);
    if (!win) goto out;

    SetFont(win->RPort, font);          /* before tabs_init: it measures */
    tabs_init(&tabs, win->RPort, labels, 2, GAD_TAB0,
              win->BorderLeft + 4, win->BorderTop + 2, width);
    tabs_add(&tabs, win);
    if (add_page()) {
        tabs_draw(&tabs, win);
        event_loop();
        rc = 0;
    }
    remove_page();
    tabs_remove(&tabs, win);
out:
    if (win) CloseWindow(win);
    if (font) CloseFont(font);
    if (vi) FreeVisualInfo(vi);
    if (scr) UnlockPubScreen(NULL, scr);
    if (GadToolsBase) CloseLibrary(GadToolsBase);
    if (GfxBase) CloseLibrary((struct Library *)GfxBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    return rc;
}
