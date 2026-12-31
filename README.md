# GadToolsTabs

A row of tabs for Intuition / GadTools windows on AmigaOS 2.04 and up, without
ClickTab, ReAction or MUI. Two files, using only intuition and graphics.library.

![The example on Workbench](docs/tabdemo.png)

The tabs are drawn with the screen's pens. Each has an invisible boolean gadget,
so a click arrives as an ordinary `IDCMP_GADGETUP`. The library draws the row and
tells you which tab was hit; the pages are your own gadget lists.

## Use it

Add `src/tabs.c` and `src/tabs.h` to your project. `IntuitionBase` and `GfxBase`
must be open.

```c
static struct Tabs tabs;                    /* static, or zero it yourself */
static const char *labels[] = { "General", "Advanced" };

SetFont(win->RPort, font);                  /* the tabs take this font */
tabs_init(&tabs, win->RPort, labels, 2, GAD_TAB0,
          win->BorderLeft + 4, win->BorderTop + 2, width);
tabs_add(&tabs, win);
/* ... add the page's gadgets, starting at tabs.y + tabs.h ... */
tabs_draw(&tabs, win);
```

| Event | Do |
|---|---|
| `IDCMP_GADGETUP` | `i = tabs_hit(&tabs, gad->GadgetID)`; if `i >= 0`, tab `i` was clicked |
| a tab was clicked | swap the page's gadgets, `tabs.active = i`, `tabs_draw()` |
| `IDCMP_REFRESHWINDOW` | `tabs_draw()` between `GT_BeginRefresh()` and `GT_EndRefresh()` |
| closing | remove the page's gadgets, `tabs_remove()`, then `CloseWindow()` |

`tabs_min_width()` gives the width at which every label fits.
[examples/tabdemo.c](examples/tabdemo.c) is a complete program.

### Watch out for

- **Switch pages after the message loop has emptied the port**, not inside it:
  waiting messages can still point at gadgets you are about to free.
- **`RemoveGList()` before `FreeGadgets()`.**
- **Add the page's list last.** `RemoveGList(win, glist, -1)` removes everything
  after it too, so permanent buttons belong in a list added earlier.
- **Keep the values outside the gadgets**, which are gone after a switch. Read
  string and integer gadgets before removing them.
- **Labels and font are not copied**: keep both until the window is closed.
- **Reserve the GadgetIDs** from `firstid` to `firstid + n - 1`.
- **To lay out again** (a resized window): `tabs_remove()`, `tabs_init()`,
  `tabs_add()`, `tabs_draw()`.
- There is no keyboard switching; add it in your `IDCMP_VANILLAKEY` handler.

## Configure it

Defaults are in `src/tabs.h`. Override them with `-D`, or copy
`src/tabs_config_template.h` to your project as `tabs_config.h` and compile with

    -DTABS_CONFIG_FILE='"tabs_config.h"'

| Setting | Default | |
|---|---|---|
| `TABS_MAX` | 8 | most tabs in one row |
| `TABS_PAD_X` | 10 | pixels left and right of a label |
| `TABS_PAD_Y` | 4 | pixels above and below a label |
| `TABS_GAP` | 2 | pixels between two tabs |
| `TABS_RAISE` | 2 | how much higher the active tab is |
| `TABS_STRETCH` | 1 | 1: fill the row's width, 0: as wide as the labels |

Use the same settings for every file that includes `tabs.h`: `TABS_MAX` changes
the size of `struct Tabs`.

## Build and test

    make            # out/tabdemo, with m68k-amigaos-gcc
    make check      # tests on the build machine, with its own C compiler

## Origin and licence

GPL-3.0-only, see [LICENSE](LICENSE). A program distributed with this code must
be under GPL-3.0-compatible terms.

The tab code is copyright (C) 2026 [Laine Jones](https://github.com/lainejones/), from [PrismRTG](https://github.com/lainejones/PrismRTG) (`tools/tabs.c`),
originally [PrismNet](https://github.com/lainejones/PrismNet). The changes are listed in [BUGFIXES.md](BUGFIXES.md), plus
the configuration and `tabs_min_width()`.
