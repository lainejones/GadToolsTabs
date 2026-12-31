# Bugs fixed since the PrismRTG version

Found in PrismRTG's `tools/tabs.c` (commit afb1a78) while making it a library.
PrismPrefs itself triggers none of them visibly: it has four tabs, a static
struct, one font, and sizes its window from the labels.

Reproduce them all on the original with the host tests (no Amiga needed):

    make check TABS_DIR=/path/to/PrismRTG/tools     # five tests fail
    make check                                      # all pass

## 1. No tabs: division by zero

- **Reproduce:** `tabs_init(&t, rp, labels, 0, 100, 4, 2, 200);`
- **Result:** `(w - need) / n` divides by 0. On a 68k that is a zero divide
  exception (guru 80000005).
- **Fix:** the spare width is shared out only if there are tabs. A negative
  count is treated as 0.

## 2. Labels wider than the row: tabs outside it

- **Reproduce:** labels "General" and "Advanced" in topaz 8 with `w` = 110
  (they need 160).
- **Result:** the last tab is drawn past `x + w`, over whatever is there or
  the window border, and its click area reaches just as far.
- **Fix:** the tabs shrink in proportion to stay inside `w`, and labels are cut
  with `TextFit()` (graphics.library V36). `tabs_min_width()` is new: it gives
  the width at which nothing is cut, to size the window with.
  A row too narrow to draw at all is widened to 8 pixels a tab.

## 3. Negative `active`: no tab selected

- **Reproduce:** `t.active = -5;` (or a `struct Tabs` on the stack, not zeroed),
  then `tabs_init()`.
- **Result:** only `active >= n` was checked, so no tab is drawn as active.
- **Fix:** `tabs_init()` sets any invalid `active` to 0. Still zero the struct:
  garbage that happens to be a valid index is kept.

## 4. `tabs_draw()` changed the window's RastPort

- **Reproduce:** `SetAPen(win->RPort, 3); tabs_draw(&t, win);` then draw a line.
- **Result:** the line has the wrong pen. The draw mode and the pen position
  are changed too.
- **Fix:** it draws through a copy of the RastPort.

## 5. `tabs_draw()` depended on the window's RastPort

- **Reproduce:** set a larger font, or a line pattern with `SetDrPt()`, on
  `win->RPort` after `tabs_init()`, then `tabs_draw()` (e.g. at a refresh).
- **Result:** labels in a font the row was not measured for, dashed tab edges.
- **Fix:** `tabs_init()` remembers the font, and `tabs_draw()` sets it and solid
  patterns in its copy of the RastPort.
