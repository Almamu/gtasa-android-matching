// Partial: declarations are added as decompiled units need them.
#pragma once

class CVector;

class CEntryExitManager
{
public:
    static bool Save();
    static bool Load();
    static void GetPositionRelativeToOutsideWorld(CVector &posn);
};
