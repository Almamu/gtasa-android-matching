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
    static void SetChunksToLoad(int num, bool AddTo);
    static void DoPCScreenChange(Bool bLastOne, Bool change);
    static void RenderSplash();
};
