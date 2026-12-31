/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Laine Jones
 *
 * GadToolsTabs: a row of tabs for GadTools windows (OS 2.04+, no ClickTab).
 * The tabs are drawn with the screen's pens; each has an invisible Intuition
 * gadget for the click. See README.md.
 *
 * From PrismRTG (tools/tabs.h), originally PrismNet. Modified 2026-12-31:
 * compile-time configuration, tabs_min_width(), the fixes in BUGFIXES.md.
 */
#ifndef GADTOOLS_TABS_H
#define GADTOOLS_TABS_H

#include <exec/types.h>
#include <intuition/intuition.h>

/* ---- configuration ----------------------------------------------------
 * Override any of these with -D, or put them in a header of your own and
 * name it: -DTABS_CONFIG_FILE='"tabs_config.h"' (tabs_config_template.h is
 * a start). Use the same settings for every file that includes tabs.h:
 * TABS_MAX changes the size of struct Tabs. */
#ifdef TABS_CONFIG_FILE
#include TABS_CONFIG_FILE
#endif

#ifndef TABS_MAX
#define TABS_MAX 8              /* most tabs in one row */
#endif
#ifndef TABS_PAD_X
#define TABS_PAD_X 10           /* pixels left and right of a label */
#endif
#ifndef TABS_PAD_Y
#define TABS_PAD_Y 4            /* pixels above and below a label */
#endif
#ifndef TABS_GAP
#define TABS_GAP 2              /* pixels between two tabs */
#endif
#ifndef TABS_RAISE
#define TABS_RAISE 2            /* how much higher the active tab is */
#endif
#ifndef TABS_STRETCH
#define TABS_STRETCH 1          /* 1: fill the row's width, 0: as wide as the labels */
#endif

#if TABS_MAX < 1
#error "TABS_MAX must be at least 1"
#endif
#if TABS_PAD_X < 4
#error "TABS_PAD_X must be at least 4"
#endif
#if TABS_GAP < 0 || TABS_GAP > TABS_PAD_X
#error "TABS_GAP must be 0..TABS_PAD_X"
#endif
#if TABS_RAISE < 0 || TABS_RAISE >= TABS_PAD_Y
#error "TABS_RAISE must be 0..TABS_PAD_Y-1"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Zero it before the first tabs_init (static, or memset). Only active is
 * meant to be written by the program. */
struct Tabs {
    struct Gadget    gad[TABS_MAX];
    const char     **labels;        /* not copied: must stay valid */
    struct TextFont *font;          /* not opened: must stay open */
    int              n, active;
    UWORD            firstid;       /* GadgetID of tab 0; tab i is firstid + i */
    WORD             x, y, w, h;    /* the tab row; the page starts at y + h */
    WORD             tx[TABS_MAX + 1];
};

/* The width at which every label fits whole, in rp's font. */
WORD  tabs_min_width(struct RastPort *rp, const char **labels, int n);
/* Lay the tabs out across x..x+w-1 at y, in rp's font (which also gives the
 * height). Narrower than tabs_min_width, tabs shrink and labels are cut.
 * Keeps active if it is still a valid tab. Never call it between tabs_add
 * and tabs_remove: it rewrites the gadgets. */
void  tabs_init(struct Tabs *t, struct RastPort *rp, const char **labels, int n,
                UWORD firstid, WORD x, WORD y, WORD w);
/* Add the click gadgets to the window, remove them again. */
void  tabs_add(struct Tabs *t, struct Window *win);
void  tabs_remove(struct Tabs *t, struct Window *win);
/* Draw the row (and the top edge of the page under it). Leaves the window's
 * RastPort as it was. */
void  tabs_draw(struct Tabs *t, struct Window *win);
/* GadgetID -> tab index, or -1 if it is not one of ours */
int   tabs_hit(const struct Tabs *t, UWORD id);

#ifdef __cplusplus
}
#endif

#endif
