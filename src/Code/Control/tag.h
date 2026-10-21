// Partial: declarations are added as decompiled units need them.
#pragma once

struct RpAtomic;

class CTagManager
{
public:
    static bool Save();
    static bool Load();
    static void UpdateNumTagged();
    static void SetupAtomic(RpAtomic *pAtomic);
};
