# The Android game builds (task T065), included by the Makefile:
#
#   make game ARCH=armv7    build/game/armv7/libGTASA.so
#   make game ARCH=arm64    build/game/arm64/libGTASA.so
#
# The matching build's own objects (the same units, proven identical: build/obj, build/arm64/obj), linked again with
# the matching build's link line (build/split/link.sh, build/arm64/split/link.sh) plus the toolkit, WAMR, the hook
# wrappers (one --wrap per wrapped hook) and toolkit/patches/' patched units in place of theirs. The matching build's
# rules and outputs don't change: this only reads them. The toolkit is compiled by the NDK's own clang (tools/cc.sh
# with GTASA_CLANG=linux: the same compiler, without wine; these objects aren't compared with anything), with
# --lib's flags (no -ffinite-math-only, which would break WebAssembly's floats and the toolkit's isfinite checks) and
# no fused multiply-add (WebAssembly's float operations are separate).

ifeq ($(ARCH),arm64)
GAME_OBJ := build/arm64/obj
GAME_CHECK := build/arm64/cc
GAME_LINK := $(SPLIT64)/link.sh
GAME_MATCHING := $(OUT64)
GAME_TRIPLE := aarch64-none-linux-android
GAME_ABI := arm64-v8a
else
GAME_OBJ := build/obj
GAME_CHECK := build/cc
GAME_LINK := $(SPLIT)/link.sh
GAME_MATCHING := $(OUT)
GAME_TRIPLE := armv7-none-linux-androideabi
GAME_ABI := armeabi-v7a
endif
G := build/game/$(ARCH)
GAME_PLATFORM := android_$(ARCH)

include toolkit/wamr.mk

GAME_CC := GTASA_CLANG=linux tools/cc.sh --arch $(ARCH)
# hidden: the toolkit's and libc++'s symbols stay inside libGTASA.so (only the game's own are exported, as before)
GAME_TOOLKIT_FLAGS := -Itoolkit -I$(G)/gen $(WAMR_CFLAGS_$(ARCH)) -ffp-contract=off -fvisibility=hidden \
  -fvisibility-inlines-hidden
# the game's side (toolkit/game/, the generated wrappers and accessors): src/'s headers, the game's flags
GAME_SIDE_FLAGS := -Isrc -Isrc/OSWrapper -Itoolkit -I$(G)/gen

GAME_TOOLKIT_SRCS := $(wildcard toolkit/core/*.cpp toolkit/api/*.cpp) toolkit/backend/posix/files_posix.cpp \
  toolkit/backend/posix/net_posix.cpp \
  toolkit/backend/android/backend_android.cpp
GAME_SIDE_SRCS := toolkit/game/game.cpp toolkit/game/handles.cpp
GAME_GEN := $(G)/gen/hooks.gen.cpp $(G)/gen/classes.game.gen.cpp $(G)/gen/classes.natives.gen.cpp
GAME_WAMR_C := $(filter %.c,$(WAMR_SOURCES_$(ARCH)))
GAME_WAMR_S := $(filter %.s,$(WAMR_SOURCES_$(ARCH)))
# the units toolkit/patches/ changes, by their path under src/
GAME_PATCHES := $(patsubst toolkit/patches/%.patch,%,$(shell find toolkit/patches -name '*.patch' 2>/dev/null))

GAME_OBJS := $(patsubst %.cpp,$(G)/toolkit/%.o,$(GAME_TOOLKIT_SRCS)) \
  $(patsubst %.cpp,$(G)/side/%.o,$(GAME_SIDE_SRCS)) \
  $(G)/side/hooks.gen.o $(G)/side/classes.game.gen.o $(G)/toolkit/classes.natives.gen.o \
  $(patsubst %.c,$(G)/wamr/%.o,$(GAME_WAMR_C)) $(patsubst %.s,$(G)/wamr/%.o,$(GAME_WAMR_S))
GAME_PATCHED_OBJS := $(patsubst %,$(G)/patched/%.o,$(GAME_PATCHES))

.PHONY: game
game: $(G)/libGTASA.so

$(G)/gen/.stamp: toolkit/hooks.csv toolkit/gen/genhooks.py toolkit/api/classes.csv toolkit/gen/genclasses.py
	$(PY) toolkit/gen/genhooks.py --platform $(GAME_PLATFORM) --csv toolkit/hooks.csv --out $(G)/gen
	$(PY) toolkit/gen/genclasses.py --csv toolkit/api/classes.csv --out $(G)/gen
	@touch $@
# an empty recipe: make looks at their dates again once the stamp's rule has rewritten them
$(GAME_GEN): $(G)/gen/.stamp ;

$(G)/toolkit/%.o: %.cpp $(G)/gen/.stamp
	@mkdir -p $(@D)
	$(GAME_CC) --lib --c++ $< $@ $(GAME_TOOLKIT_FLAGS)
$(G)/toolkit/classes.natives.gen.o: $(G)/gen/classes.natives.gen.cpp
	@mkdir -p $(@D)
	$(GAME_CC) --lib --c++ $< $@ $(GAME_TOOLKIT_FLAGS)
$(G)/side/%.o: %.cpp $(G)/gen/.stamp
	@mkdir -p $(@D)
	$(GAME_CC) --c++ $< $@ $(GAME_SIDE_FLAGS)
$(G)/side/%.gen.o: $(G)/gen/%.gen.cpp
	@mkdir -p $(@D)
	$(GAME_CC) --c++ $< $@ $(GAME_SIDE_FLAGS)
$(G)/wamr/%.o: %.c
	@mkdir -p $(@D)
	$(GAME_CC) --lib --c $< $@ $(WAMR_CFLAGS_$(ARCH)) -std=gnu99 -ffp-contract=off -fvisibility=hidden -w
$(G)/wamr/%.o: %.s
	@mkdir -p $(@D)
	ndk-clang -target $(GAME_TRIPLE) -c $< -o $@

# a patched unit: a copy of its source with toolkit/patches/' change, compiled as the matching build compiles it,
# its includes still found from the original's folder
$(G)/patched/%.cpp: src/%.cpp toolkit/patches/%.cpp.patch
	@mkdir -p $(@D)
	cp $< $@
	patch -s --no-backup-if-mismatch $@ toolkit/patches/$*.cpp.patch
$(G)/patched/%.cpp.o: $(G)/patched/%.cpp
	$(GAME_CC) --c++ $< $@ -Isrc -iquote src/$(dir $*)

# the object tree: the matching build's, as links, with the patched units' objects in place of theirs; the link line:
# the matching build's, with the toolkit's objects and the --wrap flags (toolkit/gen/gamelink.py)
$(G)/libGTASA.so: $(GAME_MATCHING) $(GAME_OBJS) $(GAME_PATCHED_OBJS) toolkit/gen/gamelink.py
	$(PY) toolkit/gen/gamelink.py --objdir $(GAME_OBJ) --link $(GAME_LINK) --out-dir $(G) \
	  --wrapflags $(G)/gen/wrapflags --abi $(GAME_ABI) --checkdir $(GAME_CHECK) \
	  $(foreach p,$(GAME_PATCHES),--replace $(p)=$(G)/patched/$(p).o) $(GAME_OBJS)
	$(PY) tools/wrapcheck.py --wrapflags $(G)/gen/wrapflags @$(G)/objects.txt
	$(G)/link.sh $(G)/obj $@
