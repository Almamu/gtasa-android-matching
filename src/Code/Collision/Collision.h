// Partial: declarations are added as decompiled units need them.
#pragma once

class CBox;
class CSphere;

class CCollision
{
public:
    static bool TestSphereBox(const CSphere &sphere, const CBox &box);
};
