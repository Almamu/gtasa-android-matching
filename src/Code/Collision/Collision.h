// Partial: declarations are added as decompiled units need them.
#pragma once

class CBox;
class CColLine;
class CColSphere;
class CSphere;

class CCollision
{
public:
    static bool TestSphereBox(const CSphere &sphere, const CBox &box);
    static bool TestLineSphere(const CColLine &line, const CColSphere &sphere);
    static void SortOutCollisionAfterLoad();
};
