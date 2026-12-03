// The game's basic types.
#pragma once

typedef signed char Int8;
typedef signed char int8;
typedef short Int16;
typedef short int16;
typedef unsigned short Char16;
typedef unsigned short char16;
typedef int Int32;
typedef int int32;
typedef long long int Int64;
typedef unsigned char UInt8;
typedef unsigned char uint8;
typedef unsigned char UINT8;
typedef unsigned short UInt16;
typedef unsigned short uint16;
typedef unsigned int UInt32;
typedef unsigned int uint32;
typedef long long unsigned int UInt64;
typedef long long unsigned int uint64;
typedef char Char;
typedef unsigned char Bool8;
typedef unsigned char bool8;
typedef unsigned short Bool16;
typedef unsigned short bool16;
typedef unsigned int bool32;
typedef uint32 Bool;
typedef Char16 GxtChar;

// ---- Shared helpers ----
// Named forms for code the game writes out at many sites: entity references, screen and HUD scaling, frame timing and
// the PC HUD's player-info layout (Almamu/gtasa-pc-matching#4892, Almamu/gtasa-android-matching#2909). The names are a
// community member's, written for that report: the original's are unknown. Both projects have this same section, with
// the same definitions, in Core/dma.h: change both together. They're here, not in a header of their own, because every
// unit already includes dma.h and a newly included file is one more symbol for PC's cl 13 to number, which moves the
// count-fragile functions (docs/decompiling.md#count-fragile-functions); a macro costs nothing. A site that doesn't fit
// a helper exactly stays written out. Every expression macro is bracketed whole and brackets each argument where it's
// used.

// Entity references (CEntity::RegisterReference and CEntity::CleanUpOldReference, references.cpp).
// TIDYREF: clean up the reference *ref holds to ent, if ent is set; ref is usually &ent, cast to CEntity ** where ent
// points to a derived class. REGREF: register *ref as a reference to ent, which must be set.
// TIDYREF is a statement, an `if` with its block, not do { } while (0): every literal is a symbol for cl 13, so the 0
// would move PC's count-fragile functions from each header inline that uses it. Don't put it before an `else`.
#define TIDYREF(ent, ref) \
    if (ent) \
    { \
        (ent)->CleanUpOldReference(ref); \
    }
#define REGREF(ent, ref) ((ent)->RegisterReference(ref))

// Screen and HUD scaling. SCREEN_WIDTH/HEIGHT: the screen's size, as floats. DEFAULT_SCREEN_WIDTH/HEIGHT: the window
// RsInitialize opens before the video mode is chosen. DEFAULT_HUD_WIDTH/HEIGHT: the 640 x 448 screen the HUD, the front
// end and the scripts' coordinates are written for (name ours, not the report's: its DEFAULT_SCREEN_* are 640 x 480).
// HUD_MULT_X/Y: that screen scaled to this one. SCALE_HUD_X/Y: a size on it, scaled, the size first: PC's cl folds the
// two constants of `screenWidth / 640.0f * size` into one, which this order keeps apart. HUD_X/Y: a place measured from
// the left or top edge. HUD_RIGHT_X, HUD_BOTTOM_Y: a place measured from the right or bottom edge. HUD_CENTER_Y: a place
// above the screen's middle, whose half height is in whole pixels. Brackets are nodes for PC's cl scheduler
// (docs/decompiling.md#the-scheduler): HUD_MULT_X/Y spell their ratio out, as PC's SCREEN_SCALE_X/Y did, rather than
// going through SCREEN_WIDTH/HEIGHT, and PC's sites that write `(float)RsGlobal.screenWidth` keep it, since
// SCREEN_WIDTH's brackets moved CCamera::CalculateFrustumPlanes' code.
#define SCREEN_WIDTH ((float)RsGlobal.screenWidth)
#define SCREEN_HEIGHT ((float)RsGlobal.screenHeight)
#define DEFAULT_SCREEN_WIDTH 640
#define DEFAULT_SCREEN_HEIGHT 480
#define DEFAULT_HUD_WIDTH 640.0f
#define DEFAULT_HUD_HEIGHT 448.0f
#define HUD_MULT_X ((float)RsGlobal.screenWidth / DEFAULT_HUD_WIDTH)
#define HUD_MULT_Y ((float)RsGlobal.screenHeight / DEFAULT_HUD_HEIGHT)
#define SCALE_HUD_X(x) ((x) * HUD_MULT_X)
#define SCALE_HUD_Y(y) ((y) * HUD_MULT_Y)
#define HUD_X(x) (SCALE_HUD_X(x))
#define HUD_Y(y) (SCALE_HUD_Y(y))
#define HUD_RIGHT_X(x) (SCREEN_WIDTH - SCALE_HUD_X(x))
#define HUD_BOTTOM_Y(y) (SCREEN_HEIGHT - SCALE_HUD_Y(y))
#define HUD_CENTER_Y(y) (RsGlobal.screenHeight / 2 - SCALE_HUD_Y(y))
// the camera's view window and aspect ratio before the game's settings change them (CameraSize)
#define DEFAULT_VIEWWINDOW 0.7f
#define DEFAULT_ASPECTRATIO (4.0f / 3.0f)

// Frame timing. EVERY_N_FRAMES: true one frame in n. FLASH_EVERY_N_FRAME: on for n frames, then off for n, for n a
// power of two: the frame counter's bit worth n. SHOULD_FLASH: by the game clock, off for `off` ms, then on for `on` ms.
// EVERY_N_FRAMES spells `% n == 0`, with a 0 that `!(m_FrameCounter & 7)` doesn't have, so PC's count-fragile units
// keep their written-out tests.
#define EVERY_N_FRAMES(n) ((CTimer::m_FrameCounter % (n)) == 0)
#define FLASH_EVERY_N_FRAME(n) (CTimer::m_FrameCounter & (n))
#define SHOULD_FLASH(on, off) (CTimer::GetTimeInMilliseconds() % ((on) + (off)) > (off))
