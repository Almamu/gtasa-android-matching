# A global defined before a header's static objects

Family: 4.10

**Symptom:** the relink differs in a static constructor's literal pool and in one `.dynsym` value: a header's
file-static objects (here `specialfx.h`'s `COLMISSIONMARKER` and friends) sit one global earlier in `.bss` than in
the original.

**Try:** the global the original has first in `.bss` was defined before that header was included. `DoPrintCmd`
(DWARF line 27 of `script.cpp`, before the class statics at 133 on) goes right after `#include "script.h"`.
