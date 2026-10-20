// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"

class CTheCarGenerators
{
public:
    static bool Save();
    static bool Load();
    static void RemoveCarGenerators(uint8 level);
};
