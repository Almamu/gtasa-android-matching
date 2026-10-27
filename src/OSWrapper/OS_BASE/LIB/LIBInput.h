// Partial: declarations are added as decompiled units need them. The functions are defined in LIBInput.cpp; that
// this header declares them is unconfirmed (it declares no types, so the DWARF doesn't show it).
#pragma once

#include "../OS/OSKeyboard.h"
#include "../OS/OSPointer.h"

int LIB_PointerGetCoordinates(int deviceIndex, int *x, int *y, float *force);
float LIB_PointerGetWheel(int deviceIndex);
OSPointerState LIB_PointerGetButton(int deviceIndex, int buttonIndex);
OSPointerState LIB_KeyboardState(OSKeyboardKey key);
int LIB_KeyboardIsDown(OSKeyboardKey key);
int LIB_KeyboardPressed(OSKeyboardKey key);
