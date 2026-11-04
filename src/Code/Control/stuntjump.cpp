#include "stuntjump.h"
#include "../Audio/AudioEngine.h"
#include "../Core/Camera.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../FrontEnd/hud.h"
#include "../Peds/PlayerPed.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"

CStuntJumpPool *CStuntJumpManager::mp_poolStuntJumps;
CStuntJump *CStuntJumpManager::mp_Active;
bool CStuntJumpManager::m_bActive;
bool CStuntJumpManager::m_bHitReward;
int32 CStuntJumpManager::m_iTimer;
CStuntJumpManager::JumpState CStuntJumpManager::m_jumpState;
int32 CStuntJumpManager::m_iNumJumps;
int32 CStuntJumpManager::m_iNumCompleted;

bool CBoundBox::IsPointWithin(const CVector &vecTest)
{
    if (vecTest.x >= m_vecMin.x && vecTest.y >= m_vecMin.y && vecTest.z >= m_vecMin.z && vecTest.x <= m_vecMax.x &&
        vecTest.y <= m_vecMax.y && vecTest.z <= m_vecMax.z)
    {
        return true;
    }

    return false;
}

void CStuntJumpManager::Init()
{
    mp_poolStuntJumps = new CStuntJumpPool(NUM_STUNT_JUMPS, "Stunt Jumps");
    m_bActive = true;
}

void CStuntJumpManager::Shutdown()
{
    delete mp_poolStuntJumps;
    mp_poolStuntJumps = NULL;
}

void CStuntJumpManager::ShutdownForRestart()
{
    mp_poolStuntJumps->Empty();

    mp_Active = NULL;
    m_bHitReward = false;
    m_iTimer = 0;
    m_jumpState = JUMP_INACTIVE;
    m_iNumJumps = 0;
    m_iNumCompleted = 0;
}

// See the FAKEMATCH in Update.
static inline void SetRestore(bool &bRestore)
{
    bRestore = true;
}

void CStuntJumpManager::Update()
{
    if (mp_poolStuntJumps == NULL)
        return;

    CPed *pPlayerPed = FindPlayerPed(-1);
    CVehicle *pVehicle = pPlayerPed->m_pMyVehicle;
    CPlayerInfo *pPlayerInfo = &CWorld::Players[CWorld::PlayerInFocus];

    switch (m_jumpState)
    {
    case JUMP_INACTIVE:
    {
        if (!m_bActive)
            return;

        if (pPlayerInfo->PlayerState != 0)
            return;

        // The flag first: its 32-bit load and `ands` sit in the second, predicated block (the line table's columns
        // put the flag's test before the null test, inside parentheses).
        if (!(pPlayerPed->m_nPedFlags.bInVehicle) || pVehicle == NULL)
            return;

        if (pVehicle->GetVehicleAppearance() == APR_BOAT)
            return;

        if (pVehicle->pDriver != pPlayerPed)
            return;

        if (pVehicle->GetVehicleAppearance() == APR_PLANE || pVehicle->GetVehicleAppearance() == APR_HELI)
            return;

        if (pVehicle->m_nNoOfCollisionRecords != 0)
            return;

        float fCarSpeed = pVehicle->GetMoveSpeed().Magnitude() * 50.0f;

        if (fCarSpeed >= 20.0f)
        {
            for (int32 i = 0; i < NUM_STUNT_JUMPS; i++)
            {
                if (!mp_poolStuntJumps->GetIsFree(i))
                {
                    CStuntJump *p_stuntJump = mp_poolStuntJumps->GetSlot(i);

                    if (p_stuntJump->m_bbStart.IsPointWithin(pVehicle->GetPosition()))
                    {
                        m_jumpState = JUMP_JUMPING;
                        mp_Active = p_stuntJump;
                        m_iTimer = 0;
                        m_bHitReward = false;

                        if (!p_stuntJump->m_bFound)
                        {
                            p_stuntJump->m_bFound = true;
                            CStats::IncrementStat(144, 1.0f);
                        }

                        CTimer::SetTimeScale(0.3f);
                        TheCamera.SetCamPositionForFixedMode(mp_Active->m_vecCamera, CVector(0.0f, 0.0f, 0.0f));
                        TheCamera.TakeControl(pVehicle, 15, 2, 1);
                    }
                }
            }
        }
        break;
    }
    case JUMP_JUMPING:
    {
        if (mp_Active == NULL)
        {
            m_jumpState = JUMP_INACTIVE;
            return;
        }

        // FAKEMATCH (#1162): the restore flag is set through SetRestore (a `bool &` helper inlined away), which isn't
        // known to be the original's construct. Plainly assigned, a bool's i8 phis are sliced into i1 ones by the first
        // InstCombine (all their users are truncs) and the bInVehicle test becomes lsls/moveq instead of the original's
        // `orn`/`and #1` with a final `cbz`. Taking the address keeps the local in memory until the inliner, past the
        // first InstCombine, which canonicalises the final test's trunc to `icmp ne` so the phis stay i8. Any one of the
        // four assignments through the helper is enough. The DWARF can't tell: the helper leaves no inlined-subroutine
        // DIE and no `bool &` type (the original's CU has none either, so it wasn't a member function of a class the
        // CU describes). A `uint8 bRestore` matched too, but the DWARF says bool. No branch order avoids the slicing:
        // SliceUpIllegalIntegerPHI only follows the first-visited phi's users (InstCombinePHI.cpp:710), and the final
        // join's phi dominates the test's trunc, so InstCombine's DFS worklist reaches a phi of the web first.
        bool bRestore = false;

        if (pVehicle->m_nNoOfCollisionRecords != 0 && m_iTimer >= 100)
        {
            SetRestore(bRestore);
        }
        else
        {
            if (pPlayerInfo->PlayerState != 0)
                SetRestore(bRestore);

            // The null test leaves no code (pVehicle was dereferenced on every path here), but the columns have it:
            // the load at the flag's column, the `orn` at the `||`'s, as in the JUMP_INACTIVE case.
            if (!(pPlayerPed->m_nPedFlags.bInVehicle) || pVehicle == NULL)
                SetRestore(bRestore);

            if (pVehicle->GetStatus() == STATUS_WRECKED || pVehicle->m_nVehicleFlags.bIsDrowning ||
                pVehicle->m_nPhysicalFlags.bIsInWater)
                SetRestore(bRestore);

            if (mp_Active->m_bbEnd.IsPointWithin(pVehicle->GetPosition()))
                m_bHitReward = true;
        }

        if (bRestore)
        {
            m_jumpState = JUMP_LANDED;
            m_iTimer = 0;
        }

        Int32 OldTimer = m_iTimer;
        m_iTimer += CTimer::GetTimeElapsedInMilliseconds();

        if (OldTimer <= 1000 && m_iTimer > 1000 && FindPlayerVehicle(-1, false))
        {
            CPed *pPassenger = FindPlayerVehicle(-1, false)->PickRandomPassenger();
            if (pPassenger)
                pPassenger->Say(37, 0, 1.0f, false, false, false);
        }
        break;
    }
    case JUMP_LANDED:
    {
        m_iTimer += CTimer::GetTimeElapsedInMilliseconds();

        if (m_iTimer < 300)
            return;

        CTimer::SetTimeScale(1.0f);
        TheCamera.RestoreWithJumpCut();

        if (m_bHitReward && !mp_Active->m_bPassed)
        {
            mp_Active->m_bPassed = true;
            m_iNumCompleted++;

            int32 iScore;
            CStats::IncrementStat(145, 1.0f);

            if (m_iNumCompleted == m_iNumJumps)
                iScore = 10000;
            else
                iScore = mp_Active->m_iScore;

            pPlayerInfo->Score += iScore;

            AudioEngine.ReportFrontendAudioEvent((tAudioEvent)43, 0.0f, 1.0f);

            GxtChar *pString = TheText.Get("USJ");
            if (pString)
                CMessages::AddBigMessageQ(pString, 5000, 4);

            if (m_iNumCompleted == m_iNumJumps)
            {
                pString = TheText.Get("USJ_ALL");
                if (pString)
                    CHud::SetHelpMessage("USJ_ALL", pString, false, false, false, 0);
            }

            pString = TheText.Get("REWARD");
            if (pString)
                CMessages::AddBigMessageWithNumber(pString, 6000, 5, iScore, -1, -1, -1, -1, -1);
        }

        m_jumpState = JUMP_INACTIVE;
        mp_Active = NULL;
        break;
    }
    }
}

void CStuntJumpManager::Render()
{
}

int32 CStuntJumpManager::AddOne(const CBoundBox &r_bbStart, const CBoundBox &r_bbEnd, const CVector &r_vecCamera,
                                int32 iScore)
{
    if (mp_poolStuntJumps)
    {
        CStuntJump *p_newStuntJump = mp_poolStuntJumps->New();

        if (p_newStuntJump)
        {
            p_newStuntJump->m_bbStart = r_bbStart;
            p_newStuntJump->m_bbEnd = r_bbEnd;
            p_newStuntJump->m_vecCamera = r_vecCamera;
            p_newStuntJump->m_iScore = iScore;
            p_newStuntJump->m_bPassed = false;
            p_newStuntJump->m_bFound = false;

            m_iNumJumps++;

            return mp_poolStuntJumps->GetJustIndex(p_newStuntJump);
        }
    }

    return -1;
}

void CStuntJumpManager::SetActive(bool bNewState)
{
    m_bActive = bNewState;
}
