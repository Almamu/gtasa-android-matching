# The matching build: every unit of the original link, from its source under src/ when there is one (or, for the
# third-party libraries config/thirdparty.csv maps, under thirdparty/) and from its piece (the original's bytes, split
# by tools/split.py) otherwise, linked as the original was and compared with it.
#
#   make            build build/libGTASA.so and compare it with the original
#   make compile    only compile the decompiled and third-party units into build/cc (needs src/, thirdparty/ and the
#                   NDK, not the original)
#   make diff       check the compiled units' functions (decompiled and third-party) against the original's
#   make fakematches  list the workarounds marked FAKEMATCH in src/
#   make report     after the compare, write build/report.json for decompilati.onl (docs/progress-tracking.md);
#                   the wip/ drafts' functions that match count too
#   make report-arm64  compile the arm64 objects (make compile ARCH=arm64), then write build/arm64/report.json, the
#                   arm64 version's report: per function, build/arm64/cc against lib/arm64-v8a/libGTASA.so, and
#                   the units linked from source as linked when the arm64 build (make ARCH=arm64) is identical
#   make split      (re)write the pieces into build/split
#   make clean      remove the build's objects and output (not the pieces)
#
#   make ARCH=arm64           build build/arm64/libGTASA.so from the arm64 pieces and the units that link from source
#                             (all with an arm64 object but config/nonmatching-arm64.csv's) and compare it with
#                             lib/arm64-v8a/libGTASA.so
#   make compile ARCH=arm64   compile the same units for arm64 into build/arm64/cc
#   make diff ARCH=arm64      their functions against the arm64 original's (docs/toolchain.md#arm64-flags)
#   make split ARCH=arm64     (re)write the arm64 pieces into build/arm64/split
#
# Run inside the devenv shell (direnv exec . make). See docs/source-layout.md.

BIN   := lib/armeabi-v7a/libGTASA.so
PY    := python -B
SPLIT := build/split
SPLIT_STAMP := $(SPLIT)/.stamp
OUT   := build/libGTASA.so

.PHONY: all compile compare diff fakematches report report-arm64 split clean FORCE
.DELETE_ON_ERROR:

ARCH ?= armv7
ifeq ($(ARCH),arm64)
# the arm64 build: lib/arm64-v8a's pieces (tools/split64.py) and the units built from source (tools/configure.py
# --arch arm64), linked and compared like armv7's (docs/source-layout.md#the-arm64-build)
all: compare
BIN64 := lib/arm64-v8a/libGTASA.so
SPLIT64 := build/arm64/split
SPLIT64_STAMP := $(SPLIT64)/.stamp
OUT64 := build/arm64/libGTASA.so
SOURCES := $(shell find src thirdparty -type f 2>/dev/null | sort)
# written with make's $(file): the list is longer than one shell argument may be (128 KiB, twice over in the old echo)
build/arm64/.sources: FORCE
	@mkdir -p $(@D)
	$(file > $@.new,$(SOURCES))
	@cmp -s $@.new $@ && rm -f $@.new || mv $@.new $@
build/arm64/units.mk: config/units-arm64.csv config/nonmatching-arm64.csv config/thirdparty.csv tools/configure.py \
		build/arm64/.sources
	$(PY) tools/configure.py --arch arm64 config/units-arm64.csv -o $@
	@touch $@
include build/arm64/units.mk
-include $(ARM64_CC_OBJS:=.d)
compile: $(ARM64_CC_OBJS)
split: $(SPLIT64_STAMP)
$(SPLIT64_STAMP): $(BIN64) config/units-arm64.csv tools/split.py tools/split64.py tools/elf64.py tools/elfwriter.py \
		tools/dwarflayout.py
	$(PY) tools/split.py $(BIN64) -o $(SPLIT64)
	@touch $@
$(OUT64): $(ARM64_OBJS) $(SPLIT64_STAMP)
	$(SPLIT64)/link.sh build/arm64/obj $@
compare: $(OUT64)
	@if cmp -s $(BIN64) $(OUT64); then echo "$(OUT64): identical to the original"; \
	else $(PY) tools/split.py $(BIN64) --diff $(OUT64); echo; \
	echo "a unit linked from source doesn't match: tools/arm64link.py finds which (config/nonmatching-arm64.csv)"; \
	exit 1; fi
diff: build/arm64/units.mk $(ARM64_CC_OBJS)
	$(PY) tools/funcdiff.py $(BIN64) --list build/arm64/decompiled.txt
clean:
	rm -rf build/arm64/cc build/arm64/obj build/arm64/units build/arm64/units.mk build/arm64/decompiled.txt \
	  build/arm64/linked.txt build/arm64/.sources $(OUT64) $(OUT64).map
else ifneq ($(ARCH),armv7)
$(error ARCH is armv7 or arm64)
else

all: compare

# per-unit rules; regenerated when the units or the set of source files change
SOURCES := $(shell find src wip thirdparty -type f 2>/dev/null | sort)
build/.sources: FORCE
	@mkdir -p $(@D)
	$(file > $@.new,$(SOURCES))
	@cmp -s $@.new $@ && rm -f $@.new || mv $@.new $@
build/units.mk: config/units.csv config/nonmatching.csv config/thirdparty.csv tools/configure.py build/.sources
	$(PY) tools/configure.py config/units.csv -o $@
	@touch $@
include build/units.mk
# header dependencies, written by the compiles
-include $(CC_OBJS:=.d)

compile: $(CC_OBJS)

split: $(SPLIT_STAMP)
$(SPLIT_STAMP): $(BIN) config/units.csv tools/split.py tools/elfmodel.py tools/elfwriter.py tools/dwarflayout.py
	$(PY) tools/split.py $(BIN) -o $(SPLIT)
	@touch $@

$(OUT): $(OBJS) $(SPLIT_STAMP)
	$(SPLIT)/link.sh build/obj $@

compare: $(OUT)
	@if cmp -s $(BIN) $(OUT); then echo "$(OUT): identical to the original"; \
	else $(PY) tools/split.py $(BIN) --diff $(OUT); echo; \
	$(PY) tools/funcdiff.py $(BIN) --list build/decompiled.txt; exit 1; fi

# progress for decompilati.onl; only meaningful once the compare passed, so it depends on it
# the wip/ drafts' functions that match the original's (compiled with the rest by `make compile`)
build/wip-matching.csv: build/units.mk $(WIP_OBJS) tools/funcdiff.py
	$(PY) tools/funcdiff.py $(BIN) --matching build/wip.txt > $@

report: compare build/wip-matching.csv
	$(PY) tools/report.py $(BIN) -o build/report.json --wip-matching build/wip-matching.csv --summary

# arm64's progress for decompilati.onl (version arm64): each function of a unit with an arm64 object in build/arm64/cc
# counts when its bytes match the original's, and the units the arm64 build links from source count whole (and
# linked) when that build is identical. The arm64 objects first (all jobs unless make already runs in parallel); a
# unit that doesn't compile is left out of the report rather than failing it
report-arm64:
	$(MAKE) -k ARCH=arm64 compile $(if $(filter -j% --jobserver%,$(MAKEFLAGS)),,-j$(shell nproc)) || \
	  echo "report-arm64: some arm64 objects didn't compile; their functions count as unmatched" >&2
	@if $(MAKE) ARCH=arm64 compare $(if $(filter -j% --jobserver%,$(MAKEFLAGS)),,-j$(shell nproc)); then \
	  linked="--linked build/arm64/linked.txt"; \
	else echo "report-arm64: the arm64 build isn't identical; nothing counts as linked" >&2; linked=; fi; \
	$(PY) tools/report.py lib/arm64-v8a/libGTASA.so -o build/arm64/report.json --objects build/arm64/cc $$linked \
	  --summary

# workarounds that match but probably aren't the original's code (docs/workflow.md)
fakematches:
	@grep -rn "FAKEMATCH" src || echo "none"

# the compiled units' functions against the original's
diff: build/units.mk $(DECOMPILED)
	$(PY) tools/funcdiff.py $(BIN) --list build/decompiled.txt

clean:
	rm -rf build/obj build/cc build/units build/units.mk build/decompiled.txt build/wip.txt build/wip-matching.csv build/.sources $(OUT) $(OUT).map
endif

# the Android game builds with the modding toolkit (make game ARCH=armv7|arm64): their own rules, which only read
# the matching build's objects and link line
include toolkit/game.mk
