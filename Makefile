# SPDX-License-Identifier: GPL-3.0-only
#   make          the example, out/tabdemo (m68k-amigaos-gcc)
#   make check    the host tests (needs only a normal C compiler)
#   make clean
# Settings: make TABS_FLAGS='-DTABS_PAD_X=6'

CC         = m68k-amigaos-gcc
CPU        = -m68000
CFLAGS     = -O2 $(CPU) -noixemul -Wall -Wextra -Wno-pointer-sign
HOSTCC     = cc
HOSTCFLAGS = -g -Wall -Wextra
TABS_FLAGS =
# the directory with tabs.c and tabs.h, to run the tests on another version
TABS_DIR   = src

all: out/tabdemo

out/tabdemo: examples/tabdemo.c src/tabs.c src/tabs.h Makefile
	@mkdir -p out
	$(CC) $(CFLAGS) $(TABS_FLAGS) -Isrc examples/tabdemo.c src/tabs.c -o $@

# always rebuilt: TABS_DIR and TABS_FLAGS may differ from the last run
check:
	@mkdir -p out
	$(HOSTCC) $(HOSTCFLAGS) $(TABS_FLAGS) -Itests/fake -I$(TABS_DIR) tests/test_tabs.c $(TABS_DIR)/tabs.c -o out/test_tabs
	out/test_tabs

clean:
	rm -rf out

.PHONY: all check clean
