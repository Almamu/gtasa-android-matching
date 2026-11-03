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
#   make report-arm64  write build/arm64/report.json, the arm64 version's report: per function, the arm64 objects
#                   in build/arm64/cc against lib/arm64-v8a/libGTASA.so (none yet: 0 matching)
#   make split      (re)write the pieces into build/split
#   make clean      remove the build's objects and output (not the pieces)
#
# Run inside the devenv shell (direnv exec . make). See docs/source-layout.md.

BIN   := lib/armeabi-v7a/libGTASA.so
PY    := python -B
SPLIT := build/split
SPLIT_STAMP := $(SPLIT)/.stamp
OUT   := build/libGTASA.so

.PHONY: all compile compare diff fakematches report report-arm64 split clean FORCE
.DELETE_ON_ERROR:

all: compare

# per-unit rules; regenerated when the units or the set of source files change
SOURCES := $(shell find src wip thirdparty -type f 2>/dev/null | sort)
build/.sources: FORCE
	@mkdir -p $(@D)
	@echo '$(SOURCES)' | cmp -s - $@ || echo '$(SOURCES)' > $@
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

# arm64's progress for decompilati.onl (version arm64): no arm64 relink yet (#1680), so it doesn't depend on the
# compare; each function of a unit with an arm64 object in build/arm64/cc counts when its bytes match the original's
report-arm64:
	$(PY) tools/report.py lib/arm64-v8a/libGTASA.so -o build/arm64/report.json --objects build/arm64/cc --summary

# workarounds that match but probably aren't the original's code (docs/workflow.md)
fakematches:
	@grep -rn "FAKEMATCH" src || echo "none"

# the compiled units' functions against the original's
diff: build/units.mk $(DECOMPILED)
	$(PY) tools/funcdiff.py $(BIN) --list build/decompiled.txt

clean:
	rm -rf build/obj build/cc build/units build/units.mk build/decompiled.txt build/wip.txt build/wip-matching.csv build/.sources $(OUT) $(OUT).map
