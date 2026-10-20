#pragma once

#include "../Audio/AEWaterCannonAudioEntity.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CWaterCannon
{
public:
    UInt32 ID;
    Int16 PointClosestToOrigin;
    UInt32 LastTimeElementStored;
    CVector aPoints[32];
    CVector aSpeed[32];
    bool aPointsUsed[32];
    CAEWaterCannonAudioEntity m_AEWaterCannonAudioEntity;
    void Init();
    void Update_OncePerFrame(Int16 StreamNumber);
    void Update_NewInput(CVector *pCoors, CVector *pSpeed);
    void Render();
    void PushPeds();
};

class CWaterCannons
{
public:
    static CWaterCannon aCannons[3];
    static void Init();
    static void UpdateOne(UInt32 ID, CVector *pCoors, CVector *pSpeed);
    static void Update();
    static void Render();
};
