// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CLoadingScreen
{
public:
    static void Shutdown(bool bForce);
    static void NewChunkLoaded();
    static void Pause();
    static void Continue();
};
