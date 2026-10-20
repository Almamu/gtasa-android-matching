// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CMenuSystem
{
public:
    static uint8 num_menus_in_use;
    static void Process(int8 menu_num);
    static uint8 NumMenusInUse() { return num_menus_in_use; }
};
