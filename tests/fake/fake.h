/* SPDX-License-Identifier: GPL-3.0-only
 * Just enough of the Amiga API to run tabs.c on the build machine. */
#ifndef FAKE_H
#define FAKE_H
#include <stdint.h>
#include <stddef.h>
typedef int16_t WORD, BOOL; typedef uint16_t UWORD; typedef int32_t LONG;
typedef uint32_t ULONG; typedef uint8_t UBYTE; typedef void *APTR;
typedef char *STRPTR;
#define TRUE 1
#define FALSE 0
struct TextFont { UWORD tf_YSize, tf_XSize, tf_Baseline; };
struct TextExtent { UWORD te_Width, te_Height; };
struct RastPort { struct TextFont *Font; UWORD TxHeight, TxBaseline;
    UWORD FgPen, DrawMode, LinePtrn; UWORD *AreaPtrn; UBYTE AreaPtSz; WORD cp_x, cp_y; };
struct Screen { int dummy; };
struct DrawInfo { UWORD *dri_Pens; };
struct Gadget { struct Gadget *NextGadget; WORD LeftEdge, TopEdge, Width, Height;
    UWORD Flags, Activation, GadgetType, GadgetID; };
struct Window { struct RastPort *RPort; struct Screen *WScreen; struct Gadget *FirstGadget; };
enum { TEXTPEN = 2, SHINEPEN, SHADOWPEN, BACKGROUNDPEN = 7, HIGHLIGHTTEXTPEN };
#define GFLG_GADGHNONE 3
#define GACT_RELVERIFY 1
#define GTYP_BOOLGADGET 1
#define JAM1 0
#define SetDrPt(rp, p) ((rp)->LinePtrn = (p))
#define SetAfPt(rp, p, n) ((rp)->AreaPtrn = (p), (rp)->AreaPtSz = (n))
void SetFont(struct RastPort *, struct TextFont *);
void SetAPen(struct RastPort *, ULONG);
void SetDrMd(struct RastPort *, ULONG);
void Move(struct RastPort *, WORD, WORD);
void Draw(struct RastPort *, WORD, WORD);
void RectFill(struct RastPort *, WORD, WORD, WORD, WORD);
void Text(struct RastPort *, STRPTR, ULONG);
WORD TextLength(struct RastPort *, STRPTR, ULONG);
ULONG TextFit(struct RastPort *, STRPTR, ULONG, struct TextExtent *,
              struct TextExtent *, LONG, ULONG, ULONG);
struct DrawInfo *GetScreenDrawInfo(struct Screen *);
void FreeScreenDrawInfo(struct Screen *, struct DrawInfo *);
UWORD AddGList(struct Window *, struct Gadget *, ULONG, LONG, APTR);
UWORD RemoveGList(struct Window *, struct Gadget *, LONG);
#endif
