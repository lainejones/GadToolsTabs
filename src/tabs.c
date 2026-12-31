/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Laine Jones
 *
 * GadToolsTabs: a row of tabs for GadTools windows (see tabs.h).
 *
 *    ____________  __________  ___________
 *   / Interfaces \/ Network  \/ Startup   \
 *  |              -------------------------  <- the page edge
 *
 * The active tab is raised and open at the bottom, joined to the page; the
 * others sit a little lower with the page edge under them. Plain Intuition
 * drawing and boolean gadgets: works from OS 2.04.
 *
 * From PrismRTG (tools/tabs.c), originally PrismNet. Modified 2026-12-31:
 * compile-time configuration, the fixes in BUGFIXES.md.
 */
#include <string.h>
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <proto/intuition.h>
#include <proto/graphics.h>

#include "tabs.h"

static WORD label_width(struct RastPort *rp, const char *s)
{
    UWORD len = strlen(s);

    return TextLength(rp, (STRPTR)s, len) + 2 * TABS_PAD_X;
}

static int clamp_count(int n)
{
    return n < 0 ? 0 : n > TABS_MAX ? TABS_MAX : n;
}

void tabs_init(struct Tabs *t, struct RastPort *rp, const char **labels, int n,
               UWORD firstid, WORD x, WORD y, WORD w)
{
    WORD need = 0, extra = 0;
    int i;

    n = clamp_count(n);
    memset(t->gad, 0, sizeof(t->gad));
    t->labels = labels;
    t->n = n;
    t->firstid = firstid;
    t->x = x;
    t->y = y;
    t->w = w;
    t->h = rp->TxHeight + 2 * TABS_PAD_Y;
    if (t->active >= n) t->active = 0;
    for (i = 0; i < n; i++)
        need += label_width(rp, labels[i]);
    if (TABS_STRETCH && n && need < w)
        extra = (w - need) / n;         /* share the spare width out */
    t->tx[0] = x;
    for (i = 0; i < n; i++) {
        WORD tw = label_width(rp, labels[i]) + extra;
        struct Gadget *g = &t->gad[i];

        t->tx[i + 1] = t->tx[i] + tw;
        g->LeftEdge = t->tx[i];
        g->TopEdge = y;
        g->Width = tw - TABS_GAP;
        g->Height = t->h;
        g->Flags = GFLG_GADGHNONE;
        g->Activation = GACT_RELVERIFY;
        g->GadgetType = GTYP_BOOLGADGET;
        g->GadgetID = firstid + i;
        g->NextGadget = i + 1 < n ? &t->gad[i + 1] : NULL;
    }
}

void tabs_add(struct Tabs *t, struct Window *win)
{
    if (t->n)
        AddGList(win, &t->gad[0], ~0, t->n, NULL);
}

void tabs_remove(struct Tabs *t, struct Window *win)
{
    if (t->n)
        RemoveGList(win, &t->gad[0], t->n);
}

int tabs_hit(const struct Tabs *t, UWORD id)
{
    return id >= t->firstid && id < t->firstid + t->n ? id - t->firstid : -1;
}

void tabs_draw(struct Tabs *t, struct Window *win)
{
    struct RastPort *rp = win->RPort;
    struct DrawInfo *dri;
    UWORD shine = 2, shadow = 1, text = 1, hitext = 2, back = 0;
    WORD base = t->y + t->h - 1;
    int i;

    if (t->w < 1)
        return;
    if ((dri = GetScreenDrawInfo(win->WScreen))) {
        shine  = dri->dri_Pens[SHINEPEN];
        shadow = dri->dri_Pens[SHADOWPEN];
        text   = dri->dri_Pens[TEXTPEN];
        hitext = dri->dri_Pens[HIGHLIGHTTEXTPEN];
        back   = dri->dri_Pens[BACKGROUNDPEN];
    }
    SetDrMd(rp, JAM1);
    SetAPen(rp, back);
    RectFill(rp, t->x, t->y, t->x + t->w - 1, base);
    /* the page edge, from the window's left to right, broken by the active tab */
    SetAPen(rp, shine);
    Move(rp, t->x, base);
    Draw(rp, t->x + t->w - 1, base);

    for (i = 0; i < t->n; i++) {
        BOOL on = i == t->active;
        WORD l = t->tx[i], r = t->tx[i + 1] - TABS_GAP - 1;
        WORD top = t->y + (on ? 0 : TABS_RAISE);
        const char *s = t->labels[i];
        UWORD len = strlen(s);
        WORD tw = TextLength(rp, (STRPTR)s, len);

        if (on) {                       /* open at the bottom: join the page */
            SetAPen(rp, back);
            Move(rp, l + 1, base);
            Draw(rp, r - 1, base);
        }
        SetAPen(rp, shine);             /* left edge, top with rounded corners */
        Move(rp, l, base - (on ? 0 : 1));
        Draw(rp, l, top + 2);
        Draw(rp, l + 2, top);
        Draw(rp, r - 2, top);
        SetAPen(rp, shadow);            /* right edge */
        Move(rp, r - 1, top + 1);
        Draw(rp, r, top + 2);
        Draw(rp, r, base - (on ? 0 : 1));
        SetAPen(rp, on ? hitext : text);
        Move(rp, l + (r - l - tw) / 2, top + TABS_PAD_Y + rp->TxBaseline);
        Text(rp, (STRPTR)s, len);
    }
    if (dri)
        FreeScreenDrawInfo(win->WScreen, dri);
}
