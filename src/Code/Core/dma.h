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
