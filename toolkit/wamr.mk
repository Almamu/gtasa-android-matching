# WAMR for the Android game builds (included by toolkit/game.mk): the sources toolkit/wamr-sources.txt lists for
# android_armv7 or android_arm64, and the flags to compile them with, toolkit/wamr_config.h included first. WAMR's own
# build scripts aren't used (thirdparty/wamr/VENDOR.md). Gives, for each ARCH (armv7, arm64):
#   WAMR_SOURCES_<arch>   source paths (C and the native-call shim)
#   WAMR_CFLAGS_<arch>    definitions and include paths
WAMR_ROOT := thirdparty/wamr/core
WAMR_CONFIG := toolkit/wamr_config.h

# the rows of wamr-sources.txt for one build: all, posix, android and the build's shim
wamr_rows = $(addprefix $(WAMR_ROOT)/,$(shell awk '$$1 == "all" || $$1 == "posix" || $$1 == "android" || \
  $$1 == "$(1)" { print $$2 }' toolkit/wamr-sources.txt))

WAMR_SOURCES_armv7 := $(call wamr_rows,android_armv7)
WAMR_SOURCES_arm64 := $(call wamr_rows,android_arm64)

# what WAMR's build scripts would define for the android platform and each target
WAMR_INCLUDES := $(addprefix -I$(WAMR_ROOT)/,. iwasm/include iwasm/common iwasm/interpreter \
  shared/platform/android shared/platform/include shared/mem-alloc shared/utils)
WAMR_CFLAGS_COMMON := -include $(WAMR_CONFIG) -DBH_PLATFORM_ANDROID -D_GNU_SOURCE -DWASM_HAVE_MREMAP=1 \
  $(WAMR_INCLUDES)
# armeabi-v7a: the game's ABI is the base (soft-float) one (readelf -A lib/armeabi-v7a/libGTASA.so has no
# Tag_ABI_VFP_args), so WAMR's ARMV7 target and invokeNative_arm.s, not the _VFP ones
WAMR_CFLAGS_armv7 := $(WAMR_CFLAGS_COMMON) -DBUILD_TARGET_ARM '-DBUILD_TARGET="ARMV7"'
WAMR_CFLAGS_arm64 := $(WAMR_CFLAGS_COMMON) -DBUILD_TARGET_AARCH64 '-DBUILD_TARGET="AARCH64"'
