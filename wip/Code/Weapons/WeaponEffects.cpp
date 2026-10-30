// Partial draft: 14/14 emitted function symbols match (including constructor/destructor aliases).
// Render (3924 bytes) is not reconstructed yet; the unit stays in wip/ until the complete relink matches.
#include "Code/Weapons/WeaponEffects.h"
#include "Code/Core/Timer.h"
#include "Code/RwStuff/TxdStore.h"
#include "RWMBR/SDK/src/batextur.h"

CWeaponEffects gCrossHair[2];
RwTexture *gpCrossHairTex;
RwTexture *gpCrossHairTexFlight[2];

CWeaponEffects::CWeaponEffects()
{
}

CWeaponEffects::~CWeaponEffects()
{
}

void CWeaponEffects::Init()
{
    for (Int32 C = 0; C < 2; C++)
    {
        gCrossHair[C].m_bRender = false;
        gCrossHair[C].m_vecTargetPos = CVector(0.0f, 0.0f, 0.0f);
        gCrossHair[C].m_red = 255;
        gCrossHair[C].m_green = 0;
        gCrossHair[C].m_blue = 0;
        gCrossHair[C].m_alpha = 127;
        gCrossHair[C].m_fScale = 1.0f;
        gCrossHair[C].m_fRotate = 0.0f;
        gCrossHair[C].clearTargetTimer = 0;
        gCrossHair[C].m_type = 0;
        gCrossHair[C].m_bLockedOn = 0.0f;
    }
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("particle"), NULL);
    gpCrossHairTex = RwTextureRead("target256", "target256m");
    gpCrossHairTexFlight[0] = RwTextureRead("lockon", "lockonA");
    gpCrossHairTexFlight[1] = RwTextureRead("lockonFire", "lockonFireA");
    CTxdStore::PopCurrentTxd();
}

void CWeaponEffects::Shutdown()
{
    RwTextureDestroy(gpCrossHairTexFlight[1]);
    gpCrossHairTexFlight[1] = NULL;
    RwTextureDestroy(gpCrossHairTexFlight[0]);
    gpCrossHairTexFlight[0] = NULL;
    RwTextureDestroy(gpCrossHairTex);
    gpCrossHairTex = NULL;
}

bool8 CWeaponEffects::IsLockedOn(Int32 Index)
{
    return gCrossHair[Index].m_bLockedOn;
}

void CWeaponEffects::MarkTarget(Int32 Index, CVector vecTargetPos, uint8 red, uint8 green, uint8 blue, uint8 alpha,
                                float fScale, uint8 type)
{
    gCrossHair[Index].m_bRender = true;
    gCrossHair[Index].m_vecTargetPos = vecTargetPos;
    gCrossHair[Index].m_red = red;
    gCrossHair[Index].m_green = green;
    gCrossHair[Index].m_blue = blue;
    gCrossHair[Index].m_alpha = alpha;
    gCrossHair[Index].m_fScale = fScale;
    gCrossHair[Index].clearTargetTimer = -1;
    gCrossHair[Index].m_type = type;
}

void CWeaponEffects::ClearCrossHair(Int32 Index)
{
    gCrossHair[Index].clearTargetTimer = CTimer::GetTimeInMilliseconds() + 400;
}

void CWeaponEffects::ClearCrossHairs()
{
    for (Int32 C = 0; C < 2; C++)
        gCrossHair[C].m_bRender = false;
}

void CWeaponEffects::ClearCrossHairImmediately(Int32 Index)
{
    gCrossHair[Index].clearTargetTimer = CTimer::GetTimeInMilliseconds() - 100;
    gCrossHair[Index].m_bRender = false;
}

void CWeaponEffects::ClearAllCrosshairs()
{
    for (Int32 C = 0; C < 2; C++)
        ClearCrossHairImmediately(C);
}
