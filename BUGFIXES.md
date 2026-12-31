# Bugs fixed since the PrismRTG version

Found in PrismRTG's `tools/tabs.c` (commit afb1a78) while making it a library.
PrismPrefs itself triggers none of them visibly: it has four tabs, a static
struct, one font, and sizes its window from the labels.

Reproduce them all on the original with the host tests (no Amiga needed):

    make check TABS_DIR=/path/to/PrismRTG/tools     # one test fails
    make check                                      # all pass

## 1. No tabs: division by zero

- **Reproduce:** `tabs_init(&t, rp, labels, 0, 100, 4, 2, 200);`
- **Result:** `(w - need) / n` divides by 0. On a 68k that is a zero divide
  exception (guru 80000005).
- **Fix:** the spare width is shared out only if there are tabs. A negative
  count is treated as 0.
