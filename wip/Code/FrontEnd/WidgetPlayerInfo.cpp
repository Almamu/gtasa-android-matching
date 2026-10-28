// Work in progress: 34 of 35 functions match. Left:
// - Draw (2424 bytes, the original 2440): the swipe-colour conditions. The original tests m_bFreeAiming on its own,
//   then m_bInVehicleDontAllowWeaponChange and m_bDontAllowWeaponChange as two branches with the second load sunk
//   after the first (one expression: both are at column 152 of line 140), and lays the camera-mode switch out inline.
//   That fits an `or i1` of the two compares split by the backend; ours folds the first two bits into one test
//   (tst 0x808) and moves the switch to the end. Every condition shape tried (nested ifs, a switch, value-context
//   ||, ternaries, a second variable) compiles to the same code; a bitwise | separates m_bFreeAiming but gives an
//   `or i32` (ubfx, orrs) instead of two branches. The DWARF line table's columns pin down most of lines 138-142.
//   In the original, m_bFreeAiming (bit 3 of the flags halfword) and m_bInVehicleDontAllowWeaponChange (bit 11) are
//   tested in separate blocks with bRed's register set to 1 between them (`tst.w #8; bne` ... `movs r6, #1; lsls
//   #20; bmi`); ours folds both into `tst 0x808`. The == chain form for the camera modes (2026-10-28) changes nothing.
// PassesDisplayConditions matches since the wip sweep of 2026-10-28: its terms in the order Prefs, bDisplayHud,
//   !ms_bTakePhoto, !IsActive() (found by trying the orders; the whole expression is on one line).
#include "WidgetPlayerInfo.h"
#include "Frontend.h"
#include "HID.h"
#include "HoldEffect.h"
#include "MobileMenu.h"
#include "MobileSettings.h"
#include "TouchInterface.h"
#include "hud.h"
#include "hud_colour.h"
#include "../Control/darkel.h"
#include "../Control/script.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/Debug.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../ModelInfo/BaseModelInfo.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/Draw.h"
#include "../Renderer/Sprite.h"
#include "../Renderer/font.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/Weapon.h"
#include "../Weapons/WeaponInfo.h"
#include "../skeleton/skeleton.h"
#include "../../RWMBR/SDK/src/texdb/batexdb.h"
#include <stdio.h>
#include <string.h>

// defined in ImplEnvMap.cpp
void emu_GammaSet(unsigned char enabled);

CWidgetPlayerInfo::CWidgetPlayerInfo(const char *pszSprite, const WidgetPosition &Position)
    : CWidget(pszSprite, Position, 0x402, HID_MAPPING_VITAL_STATS)
{
    m_LastWanted = 0;
    m_LastBreathTime = 0;

    m_fSwipeLeftTime = 0.0f;
    m_fSwipeRightTime = 0.0f;

    SetTexture(m_SpriteSwipe, (char *)"SwipeArrow", true);

    CreateHoldEffect("SquareTick", true, CRGBA(255, 255, 255, 255), true);
    m_fHoldEffectPeriod = 0.5f;

    m_bAltDrawingMode = false;
}

void CWidgetPlayerInfo::Update()
{
    CWidget::Update();

    ManageAlpha();

    float fScale;

    fScale = CDraw::GetAspectRatio() > 1.9 ? 0.35f : 0.4f;

    m_RectWeapon = CRect(m_RectScreen.left + m_RectScreen.Width() * (1.0f - fScale), m_RectScreen.bottom,
                         m_RectScreen.right, m_RectScreen.bottom + fScale * m_RectScreen.Width());

    if (m_pHoldEffect)
    {
        m_pHoldEffect->SetScreenCoords(CRect(m_RectWeapon.GetCenter().x - m_RectWeapon.Width() * 0.52f,
                                             m_RectWeapon.GetCenter().y - m_RectWeapon.Width() * 0.52f,
                                             m_RectWeapon.GetCenter().x + m_RectWeapon.Width() * 0.52f,
                                             m_RectWeapon.Width() * 0.52f + m_RectWeapon.GetCenter().y));

        if (m_fTapHoldTime >= 0.5f || CHID::Use360ClassicVitalStatsHack() == true)
            m_pHoldEffect->SetProgress(0.0f);
    }

    m_bAltDrawingMode = false;

    if (CTouchInterface::GetWidget(CTouchInterface::WIDGET_WAGER) &&
        CTouchInterface::GetWidget(CTouchInterface::WIDGET_WAGER)->GetEnabled() == true)
        m_bAltDrawingMode = true;
}

bool CWidgetPlayerInfo::CoordsAreInsideWidget(const CVector2D &vecCoords, bool bUseExtraPaddingScale)
{
    if (m_RectWeapon.IsInside(vecCoords))
        return true;

    return false;
}

void CWidgetPlayerInfo::Draw()
{
    emu_GammaSet(true);

    if (this == m_pInitialTouchWidget[m_nTouchIndex])
    {
        if (CTouchInterface::GetTouchPosition(m_nTouchIndex).x < m_vecTouchAnchor[m_nTouchIndex].x - SWIPE_DISTANCE)
            m_fSwipeLeftTime = 0.66f;

        if (CTouchInterface::GetTouchPosition(m_nTouchIndex).x > m_vecTouchAnchor[m_nTouchIndex].x + SWIPE_DISTANCE)
            m_fSwipeRightTime = 0.66f;
    }

    m_fSwipeLeftTime = CMaths::Max(m_fSwipeLeftTime - m_fElapsedTime, 0.0f);

    bool bRed = true;
    bool bArmed = false;

    CPlayerPed *pPlayer = FindPlayerPed(-1);
    if (pPlayer)
    {
        for (int32 i = 0; i < 13; i++)
        {
            if (pPlayer->m_WeaponSlots[i].m_eWeaponType != WEAPONTYPE_UNARMED)
            {
                bArmed = true;
                break;
            }
        }

        if (bArmed && pPlayer->IsPedShootable() == true && pPlayer->GetPedState() != PED_ANSWER_MOBILE &&
            !CWorld::Players[CWorld::FindPlayerSlotWithPedPointer(pPlayer)].pRemoteVehicle &&
            !CDarkel::FrenzyOnGoing() && !pPlayer->m_pAttachToEntity &&
            !pPlayer->GetPedIntelligence()->GetTaskJetPack() && !pPlayer->GetWeaponLockOnTarget() &&
            !pPlayer->GetPlayerData()->m_bFreeAiming && !pPlayer->GetPlayerData()->m_bInVehicleDontAllowWeaponChange &&
            !pPlayer->GetPlayerData()->m_bDontAllowWeaponChange && TheCamera.PlayerWeaponMode.Mode != 7 &&
            TheCamera.PlayerWeaponMode.Mode != 8 && TheCamera.PlayerWeaponMode.Mode != 34 &&
            TheCamera.PlayerWeaponMode.Mode != 39 && TheCamera.PlayerWeaponMode.Mode != 40 &&
            TheCamera.PlayerWeaponMode.Mode != 42 && TheCamera.PlayerWeaponMode.Mode != 46 &&
            TheCamera.PlayerWeaponMode.Mode != 51 && TheCamera.PlayerWeaponMode.Mode != 52)
            bRed = false;
    }

    if (m_fSwipeLeftTime > 0.0f)
    {
        CRect RectLeftSwipe(m_RectWeapon.left + m_RectWeapon.Width() * -0.2f,
                            m_RectWeapon.bottom + m_RectWeapon.Height() * 0.1f, m_RectWeapon.left,
                            m_RectWeapon.top - m_RectWeapon.Height() * 0.1f);
        m_SpriteSwipe.Draw(RectLeftSwipe, bRed ? CRGBA(255, 0, 0, m_fSwipeLeftTime * m_Color.alpha)
                                               : CRGBA(255, 255, 255, m_fSwipeLeftTime * m_Color.alpha));
    }

    m_fSwipeRightTime = CMaths::Max(m_fSwipeRightTime - m_fElapsedTime, 0.0f);

    if (m_fSwipeRightTime > 0.0f)
    {
        CRect RectRightSwipe(m_RectWeapon.right + m_RectWeapon.Width() * 0.2f,
                             m_RectWeapon.bottom + m_RectWeapon.Height() * 0.1f, m_RectWeapon.right,
                             m_RectWeapon.top - m_RectWeapon.Height() * 0.1f);
        m_SpriteSwipe.Draw(RectRightSwipe, bRed ? CRGBA(255, 0, 0, m_fSwipeRightTime * m_Color.alpha)
                                                : CRGBA(255, 255, 255, m_fSwipeRightTime * m_Color.alpha));
    }

    if (FrontEndMenuManager.m_PrefsDisplayHud && CTheScripts::bDisplayHud)
    {
        CPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].pPed;

        char TempString[200];
        GxtChar GxtTempString[200];

        CFont::SetBackground(false, false);
        CFont::SetProportional(false);
        CFont::SetFontStyle(CFont::UsingEFIGSLanguage ? 3 : 5);
        CFont::SetOrientation(2);
        CFont::SetRightJustifyWrap(0.0f);
        CFont::SetEdge(1);
        CFont::SetScale(m_RectScreen.Width() * 0.006);
        CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.alpha));
        CFont::SetColor(HudColour.GetRGB(5, m_Color.alpha));

        sprintf(TempString, "%02d:%02d", CClock::GetGameClockHours(), CClock::GetGameClockMinutes());
        AsciiToGxtChar(TempString, GxtTempString);

        float fTextX = m_bAltDrawingMode ? m_RectScreen.right : m_RectScreen.left + m_RectScreen.Width() * 0.55f;
        CFont::PrintString(fTextX, m_RectScreen.bottom + m_RectScreen.Height() * 0.05f, GxtTempString);

        CFont::SetProportional(false);
        CFont::SetBackground(false, false);
        CFont::SetOrientation(2);
        CFont::SetRightJustifyWrap(0.0f);
        CFont::SetFontStyle(CFont::UsingEFIGSLanguage ? 3 : 5);
        CFont::SetDropShadowPosition(0);
        CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.alpha));
        CFont::SetEdge(1);
        CFont::SetScale(m_RectScreen.Width() * 0.00525f);

        if (CWorld::Players[CWorld::PlayerInFocus].DisplayScore >= 0)
        {
            CFont::SetColor(HudColour.GetRGB(1, m_Color.alpha));
        }
        else
        {
            CFont::SetColor(HudColour.GetRGB(0, m_Color.alpha));
        }

        sprintf(TempString, "$%d", CWorld::Players[CWorld::PlayerInFocus].DisplayScore);
        AsciiToGxtChar(TempString, GxtTempString);

        if (CWorld::Players[CWorld::PlayerInFocus].DisplayScore >= 10000000)
            CFont::SetScale(m_RectScreen.Width() * 0.00485f);

        CFont::PrintString(fTextX, m_RectScreen.bottom + m_RectScreen.Height() * 0.255f, GxtTempString);

        if (m_bAltDrawingMode)
            return;

        RenderHealthBar(CWorld::PlayerInFocus, m_RectScreen.bottom + m_RectScreen.Height() * 0.455f);
        RenderArmorBar(CWorld::PlayerInFocus, m_RectScreen.bottom + m_RectScreen.Height() * 0.565f);

        if (CWorld::Players[1].pPed)
        {
            RenderHealthBar(1, m_RectScreen.bottom + m_RectScreen.Height() * 1.455f);
            RenderArmorBar(1, m_RectScreen.bottom + m_RectScreen.Height() * 1.565f);
        }

        if (pPlayerPed->GetPedIntelligence()->GetTaskSwim() ||
            (pPlayerPed->m_nPedFlags.bInVehicle && pPlayerPed->m_pMyVehicle &&
             pPlayerPed->m_pMyVehicle->m_nPhysicalFlags.bIsInWater &&
             pPlayerPed->m_pMyVehicle->m_nVehicleFlags.bIsDrowning) ||
            (pPlayerPed->GetPlayerData()->m_fBreath <
                 CStats::GetFatAndMuscleModifier(STAT_MODIFIER_BREATH_UNDERWATER) &&
             m_LastBreathTime + 500 > CTimer::GetTimeInMilliseconds()))
        {
            RenderBreathBar(CWorld::PlayerInFocus, m_RectScreen.bottom + m_RectScreen.Height() * 0.675f);
            m_LastBreathTime = CTimer::GetTimeInMilliseconds();
        }

        DrawWeaponIcon(pPlayerPed, m_RectWeapon, m_Color.alpha);

        if (CWorld::Players[1].pPed)
        {
            CRect rectPlayerTwoWeapon(m_RectWeapon.left, m_RectWeapon.bottom + m_RectScreen.Height(),
                                      m_RectWeapon.right, m_RectWeapon.top + m_RectScreen.Height());
            DrawWeaponIcon(CWorld::Players[1].pPed, rectPlayerTwoWeapon, m_Color.alpha);
        }

        if (m_pHoldEffect)
            m_pHoldEffect->ExplicitRender();

        DrawAmmo(pPlayerPed, m_RectWeapon, m_Color.alpha);

        if (CWorld::Players[1].pPed)
        {
            CRect rectPlayerTwoWeapon(m_RectWeapon.left, m_RectWeapon.bottom + m_RectScreen.Height(),
                                      m_RectWeapon.right, m_RectWeapon.top + m_RectScreen.Height());
            DrawAmmo(CWorld::Players[1].pPed, rectPlayerTwoWeapon, m_Color.alpha);
        }

        DrawWanted();
    }

    emu_GammaSet(false);
}

void CWidgetPlayerInfo::DrawWeaponIcon(CPed *pPlayerPed, CRect RectWeapon, float fWeaponAlpha)
{
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);

    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(pPlayerPed->GetWeapon()->GetWeaponType(), 1);

    if (pWeaponInfo->m_modelId > 0)
    {
        TextureDatabaseRuntime::Register(TextureDatabaseRuntime::GetDatabase("gta3"));

        char textureName[64];
        char modelName[32];

        strcpy(modelName, CModelInfo::GetModelInfo(pWeaponInfo->m_modelId)->GetModelName());
        snprintf(textureName, 64, "%sicon", modelName);
        RwTexture *pTexture = RwTextureRead(textureName, "");

        if (!pTexture)
        {
            rwstrupr(modelName);
            snprintf(textureName, 64, "%sicon", modelName);
            pTexture = RwTextureRead(textureName, "");
        }

        if (pTexture)
        {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(pTexture));

            CSprite::RenderOneXLUSprite(RectWeapon.left + RectWeapon.Width() * 0.5f,
                                        RectWeapon.bottom + RectWeapon.Height() * 0.5f, 10.0f,
                                        RectWeapon.Width() * 0.5f, RectWeapon.Height() * 0.5f, 255, 255, 255, 255, 1.0f,
                                        (int)fWeaponAlpha, 0, 0, 0.0f, 0.0f);

            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        }
    }
    else
    {
        CHud::Sprites[0].Draw(RectWeapon, CRGBA(255, 255, 255, fWeaponAlpha));
    }
}

void CWidgetPlayerInfo::DrawAmmo(CPed *pPlayerPed, CRect RectWeapon, float fWeaponAlpha)
{
    Int32 nAmmo = pPlayerPed->GetWeapon()->m_nAmmoTotal;

    if (CMaths::Min(nAmmo - pPlayerPed->GetWeapon()->GetWeaponAmmoInClip(), 9999.0f) == 9999.0f ||
        CDarkel::FrenzyOnGoing() || pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
        pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR ||
        (pPlayerPed->GetWeapon()->m_eWeaponType >= WEAPONTYPE_DILDO1 &&
         pPlayerPed->GetWeapon()->m_eWeaponType < WEAPONTYPE_GRENADE) ||
        pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_PARACHUTE ||
        CWeaponInfo::GetWeaponInfo(pPlayerPed->GetWeapon()->GetWeaponType(), 1)->GetWeaponFireType() == FIRETYPE_USE ||
        CWeaponInfo::GetWeaponInfo(pPlayerPed->GetWeapon()->GetWeaponType(), 1)->m_nWeaponSlot < 2)
        return;

    int32 nClipSize =
        CWeaponInfo::GetWeaponInfo(pPlayerPed->GetWeapon()->GetWeaponType(), pPlayerPed->GetWeaponSkill())->m_nAmmo;

    if (nClipSize > 1 && nClipSize < 1000)
    {
        if (pPlayerPed->GetWeapon()->GetWeaponType() == WEAPONTYPE_FLAMETHROWER)
            sprintf(gString, "%d-%d", (nAmmo - pPlayerPed->GetWeapon()->GetWeaponAmmoInClip()) / 10,
                    pPlayerPed->GetWeapon()->GetWeaponAmmoInClip() / 10);
        else
            sprintf(gString, "%d-%d", nAmmo - pPlayerPed->GetWeapon()->GetWeaponAmmoInClip(),
                    pPlayerPed->GetWeapon()->GetWeaponAmmoInClip());
    }
    else
    {
        sprintf(gString, "%d", nAmmo);
    }

    AsciiToGxtChar(gString, gGxtString);

    CFont::SetBackground(false, false);
    CFont::SetOrientation(0);
    CFont::SetCentreSize(RsGlobal.screenWidth / 640.0f * 640.0f);
    CFont::SetProportional(true);
    CFont::SetFontStyle(CFont::UsingEFIGSLanguage ? 1 : 6);
    CFont::SetEdge(1);
    CFont::SetColor(HudColour.GetRGB(3, fWeaponAlpha));
    CFont::SetDropColor(CRGBA(0, 0, 0, fWeaponAlpha));

    float fTextScale = m_RectScreen.Width() * 0.0055;
    CFont::SetScale(fTextScale);

    float fAvailableWidth = m_RectScreen.Width() * 0.425f;

    float fLength = CFont::GetStringWidth(gGxtString, true, false);

    if (fLength > fAvailableWidth)
    {
        fTextScale *= fAvailableWidth / fLength;
        CFont::SetScale(fTextScale);
    }

    CFont::PrintString(RectWeapon.Width() * 0.5 + RectWeapon.left, RectWeapon.Height() * 0.9f + RectWeapon.bottom,
                       gGxtString);
}

void CWidgetPlayerInfo::RenderHealthBar(Int32 Player, float fTop)
{
    if (CHud::m_ItemToFlash == 4 && CTimer::GetTimeInMilliseconds() % 350 <= 150)
        return;

    if ((int32)CWorld::Players[Player].pPed->m_nHealth < 10 && CTimer::GetTimeInMilliseconds() % 350 <= 150)
        return;

    {
        float fMaxHealthPct = CMaths::Min(CStats::GetStatValue(24) / 1000.0f, 1.0f);
        uint16 nHealthBarSize = fMaxHealthPct * m_RectScreen.Width() * 0.55f;
        float fHealthBarValue = CWorld::Players[Player].pPed->m_nHealth / CWorld::Players[Player].MaxHealth * 100.0f;

        CSprite2d::DrawBarChart((int)(m_RectScreen.left + m_RectScreen.Width() * 0.55f - nHealthBarSize), (int)fTop,
                                nHealthBarSize, (int)(m_RectScreen.Height() * 0.095f), fHealthBarValue, 0, false, true,
                                HudColour.GetRGB(0, m_Color.alpha), CRGBA(0, 0, 0, 0));
    }
}

void CWidgetPlayerInfo::RenderBreathBar(Int32 Player, float fTop)
{
    if (CHud::m_ItemToFlash == 10 && CTimer::GetTimeInMilliseconds() % 350 <= 150)
        return;

    {
        float fBreathRatio = CMaths::Min(CWorld::Players[Player].pPed->GetPlayerData()->m_fBreath /
                                             CStats::GetFatAndMuscleModifier(STAT_MODIFIER_BREATH_UNDERWATER),
                                         1.0f);

        CSprite2d::DrawBarChart((int)m_RectScreen.left, (int)fTop, (int)(m_RectScreen.Width() * 0.55f),
                                (int)(m_RectScreen.Height() * 0.095f), fBreathRatio * 100.0f, 0, false, true,
                                CRGBA(137, 162, 192, m_Color.alpha), CRGBA(0, 0, 0, 0));
    }
}

void CWidgetPlayerInfo::RenderArmorBar(Int32 Player, float fTop)
{
    if ((CHud::m_ItemToFlash != 3 || CTimer::GetTimeInMilliseconds() % 350 > 150) &&
        (CHud::m_ItemToFlash == 3 || CWorld::Players[Player].pPed->m_nArmour > 1.0f))
    {
        uint16 nArmorBarSize =
            m_RectScreen.Width() * CMaths::Min(CWorld::Players[Player].MaxArmour / 150.0f, 1.0f) * 0.55f;
        float fArmorPct =
            CMaths::Min(CWorld::Players[Player].pPed->m_nArmour / CWorld::Players[Player].MaxArmour, 1.0f);

        CSprite2d::DrawBarChart((int)(m_RectScreen.left + m_RectScreen.Width() * 0.55f - nArmorBarSize), (int)fTop,
                                nArmorBarSize, (int)(m_RectScreen.Height() * 0.095f), fArmorPct * 100.0f, 0, false,
                                true, HudColour.GetRGB(5, m_Color.alpha), CRGBA(0, 0, 0, 0));
    }
}

void CWidgetPlayerInfo::DrawWanted()
{
    bool8 wait_frame = true;

    int nWantedLevel = FindPlayerWanted(-1)->m_WantedLevel;
    int nWantedParole = FindPlayerWanted(-1)->m_WantedLevelBeforeParole;

    if (m_LastWanted != nWantedLevel)
    {
        m_LastWanted = nWantedLevel;
        wait_frame = false;
    }

    if ((nWantedLevel > 0 && wait_frame) || nWantedParole > 0)
    {
        CFont::SetBackground(false, false);
        CFont::SetOrientation(2);
        CFont::SetProportional(true);
        CFont::SetFontStyle(CFont::UsingEFIGSLanguage ? 0 : 4);

        char TempString[20];
        GxtChar GxtTempString[20];

        strcpy(TempString, "]");
        AsciiToGxtChar(TempString, GxtTempString);

        float fTextX = m_RectScreen.right;

        float WantedStartY = m_RectScreen.top - CFont::GetHeight(false);
        if (CDraw::GetAspectRatio() > 1.9)
            WantedStartY -= 30.0f;

        for (Int32 ndxStar = 0; ndxStar < 6; ndxStar++)
        {
            CFont::SetEdge(1);
            CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.alpha));
            CFont::SetScale(m_RectScreen.Width() * 0.007);

            if (nWantedLevel > ndxStar &&
                (CTimer::GetTimeInMilliseconds() > FindPlayerWanted(-1)->m_LastTimeWantedLevelChanged + 2000 ||
                 CTimer::GetTimeInMilliseconds() % 350 > 150))
            {
                CFont::SetColor(HudColour.GetRGB(7, m_Color.alpha));
                CFont::PrintString(fTextX, WantedStartY, GxtTempString);
                CFont::RenderFontBuffer();
            }
            else if (nWantedParole > ndxStar && CTimer::GetTimeInMilliseconds() % 350 > 150)
            {
                CFont::SetColor(CRGBA(HudColour.value[7].red * 0.8f, HudColour.value[7].green * 0.8f,
                                      HudColour.value[7].blue * 0.8f, m_Color.alpha));
                CFont::PrintString(fTextX, WantedStartY, GxtTempString);
                CFont::RenderFontBuffer();
            }
            else if (nWantedLevel <= ndxStar)
            {
                CFont::SetEdge(0);
                CFont::SetColor(CRGBA(0, 0, 0, m_Color.alpha * 0.7f));
                CFont::SetScale(m_RectScreen.Width() * 0.0075);
                CFont::PrintString(fTextX, WantedStartY, GxtTempString);
                CFont::RenderFontBuffer();
            }

            fTextX -= m_RectScreen.Width() * 0.15f;
        }

        CFont::SetEdge(0);
    }
}

bool CWidgetPlayerInfo::PassesDisplayConditions()
{
    if (MobileSettings::Get(MS_DebugCam) && (CTimer::m_UserPause || CTimer::m_CodePause))
        return m_nFrameCount > 5;

    return FrontEndMenuManager.m_PrefsDisplayHud && CTheScripts::bDisplayHud && !CWeapon::ms_bTakePhoto &&
           !gMobileMenu.IsActive() && gbCineyCamProcessedOnFrame != CTimer::m_FrameCounter && !TheCamera.m_WideScreenOn;
}

bool CWidgetPlayerInfo::IsHeldDown()
{
    if (CHID::Implements(HID_MAPPING_VITAL_STATS))
        return GetTapHoldTime() >= GetHoldEffectPeriod();

    return GetTapHoldTime() >= GetHoldEffectPeriod();
}

bool CWidgetPlayerInfo::IsSwipedLeft()
{
    if (CHID::Replaces(HID_MAPPING_PREV_WEAPON) == true)
        return CHID::IsJustPressed(HID_MAPPING_PREV_WEAPON);

    if (CHID::Implements(HID_MAPPING_PREV_WEAPON) == true && CHID::IsJustPressed(HID_MAPPING_PREV_WEAPON))
        return true;

    return CWidget::IsSwipedLeft();
}

bool CWidgetPlayerInfo::IsSwipedRight()
{
    if (CHID::Replaces(HID_MAPPING_NEXT_WEAPON) == true)
        return CHID::IsJustPressed(HID_MAPPING_NEXT_WEAPON);

    if (CHID::Implements(HID_MAPPING_NEXT_WEAPON) == true && CHID::IsJustPressed(HID_MAPPING_NEXT_WEAPON))
        return true;

    if (CHID::GetInputType() == HID_INPUT_TYPE_TOUCH && IsReleased(NULL))
        return true;

    return CWidget::IsSwipedRight();
}

void CWidgetPlayerInfo::DrawHelpIcon(const char *pszCharacters, float fX, float fY, float fHeight, int nAlpha)
{
    if (CHID::Implements(m_HIDMapping) == true)
        CHID::DrawHelpIcon(pszCharacters, m_HIDMapping, fX, fY, fHeight, nAlpha, false);
    else
    {
        CPlayerPed *pPlayer = FindPlayerPed(-1);
        if (pPlayer)
            DrawWeaponIcon(pPlayer, CRect(fX, fY, fX + fHeight, fY + fHeight), nAlpha);
    }
}
