# The matching build: every unit of the original link, from its source under src/ when there is one and from its
# piece (the original's bytes, split by tools/split.py) otherwise, linked as the original was and compared with it.
#
#   make            build build/libGTASA.so and compare it with the original
#   make compile    only compile the decompiled units into build/cc (needs src/ and the NDK, not the original)
#   make diff       check the decompiled units' functions against the original's
#   make fakematches  list the workarounds marked FAKEMATCH in src/
#   make report     after the compare, write build/report.json for decompilati.onl (docs/progress-tracking.md)
#   make split      (re)write the pieces into build/split
#   make clean      remove the build's objects and output (not the pieces)
#
# Run inside the devenv shell (direnv exec . make). See docs/source-layout.md.
#
# PREBUILT=DIR takes the compiled objects from DIR/<object> instead of compiling src/ (CI's trusted half, which links
# what a pull request's untrusted half compiled; docs/workflow.md#ci).

BIN   := lib/armeabi-v7a/libGTASA.so
PY    := python -B
SPLIT := build/split
SPLIT_STAMP := $(SPLIT)/.stamp
OUT   := build/libGTASA.so

PREBUILT ?=

.PHONY: all compile compare diff fakematches report split clean FORCE
.DELETE_ON_ERROR:

all: compare

# per-unit rules; regenerated when the units or the set of source files change
SOURCES := $(shell find src -type f 2>/dev/null | sort)
build/.sources: FORCE
	@mkdir -p $(@D)
	@echo '$(SOURCES) $(PREBUILT)' | cmp -s - $@ || echo '$(SOURCES) $(PREBUILT)' > $@
build/units.mk: config/units.csv config/nonmatching.csv tools/configure.py build/.sources
	$(PY) tools/configure.py config/units.csv -o $@ $(if $(PREBUILT),--prebuilt '$(PREBUILT)')
	@touch $@
include build/units.mk
# header dependencies, written by the compiles; never read for prebuilt objects (they come from elsewhere)
ifeq ($(PREBUILT),)
-include $(CC_OBJS:=.d)
endif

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
report: compare
	$(PY) tools/report.py $(BIN) -o build/report.json --summary

# workarounds that match but probably aren't the original's code (docs/workflow.md)
fakematches:
	@grep -rn "FAKEMATCH" src || echo "none"

# the decompiled units' functions against the original's
diff: build/units.mk $(DECOMPILED)
	$(PY) tools/funcdiff.py $(BIN) --list build/decompiled.txt

clean:
	rm -rf build/obj build/cc build/units build/units.mk build/decompiled.txt build/.sources $(OUT) $(OUT).map
