#include "user.h"
#include "Game.h"
#include "World.h"
#include "player.h"
#include "zones.h"
#include "../Control/entryexits.h"
#include "../FrontEnd/hud.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/PlayerPed.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"
#include <string.h>

CPlaceName CUserDisplay::PlaceName;
COnscreenTimer CUserDisplay::OnscnTimer;
CCurrentVehicle CUserDisplay::CurrentVehicle;

CPlaceName::CPlaceName()
{
    pNavZone = NULL;
    Timer = 0;
}

void CPlaceName::Init()
{
    pNavZone = NULL;
    Timer = 0;
}

GxtChar *CPlaceName::GetForMap(float x, float y)
{
    CVector PlayerPos(0.0f, 0.0f, 0.0f);
    {
        CPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].pPed;
        if (pPlayerPed)
        {
            if (pPlayerPed->m_nPedFlags.bInVehicle)
                PlayerPos = pPlayerPed->m_pMyVehicle->GetPosition();
            else
            {
                PlayerPos = pPlayerPed->GetPosition();
                CEntryExitManager::GetPositionRelativeToOutsideWorld(PlayerPos);
            }
        }
    }
    CVector CursorPos(x, y, PlayerPos.z);
    CZone *CurrNavZone = CTheZones::FindSmallestZoneForPosition(&CursorPos, false);
    return CurrNavZone->GetTranslatedName();
}

void CPlaceName::Process()
{
    CPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].pPed;
    CVector PlayerPos;
    if (pPlayerPed->m_nPedFlags.bInVehicle)
        PlayerPos = pPlayerPed->m_pMyVehicle->GetPosition();
    else
    {
        PlayerPos = pPlayerPed->GetPosition();
        CEntryExitManager::GetPositionRelativeToOutsideWorld(PlayerPos);
    }

    CZone *CurrNavZone = CTheZones::FindSmallestZoneForPosition(&PlayerPos, false);
    Bool8 bNewZone;

    if (!CurrNavZone)
        Init();

    if (((CurrNavZone == pNavZone || CGame::currArea != AREA_MAIN_MAP) && pNavZone) ||
        (pNavZone && CurrNavZone && CurrNavZone->TextLabel == pNavZone->TextLabel))
    {
        if (Timer)
            Timer--;
    }
    else
    {
        pNavZone = CurrNavZone;
        Timer = 250;
    }

    Display();
}

void CPlaceName::Display()
{
    GxtChar *DisplayName;
    if (pNavZone)
        DisplayName = pNavZone->GetTranslatedName();
    else
        DisplayName = NULL;
    CHud::SetZoneName(DisplayName, false);
}

void CPlaceName::ProcessAfterFrontEndShutDown()
{
    CHud::m_ZoneState = CHud::ZONE_OFF;
    CHud::m_pLastZoneName = NULL;
    Timer = 250;
}

CCurrentVehicle::CCurrentVehicle()
{
    pCurrentVehicle = NULL;
}

void CCurrentVehicle::Init()
{
    pCurrentVehicle = NULL;
}

void CCurrentVehicle::Process()
{
    CPlayerInfo *pLocalPlayer = &CWorld::Players[CWorld::PlayerInFocus];
    if (pLocalPlayer->pPed->m_nPedFlags.bInVehicle)
        pCurrentVehicle = pLocalPlayer->pPed->m_pMyVehicle;
    else
        pCurrentVehicle = NULL;
    Display();
}

void CCurrentVehicle::Display()
{
    if (pCurrentVehicle)
    {
        const char *AsciiDisplayName =
            ((CVehicleModelInfo *)CModelInfo::GetModelInfo(pCurrentVehicle->GetModelIndex()))->GetGameName();
        GxtChar *DisplayName = TheText.Get(AsciiDisplayName);
        CHud::SetVehicleName(DisplayName);
    }
    else
        CHud::SetVehicleName(NULL);
}

void CUserDisplay::Init()
{
    PlaceName.Init();
    OnscnTimer.Init();
    CurrentVehicle.Init();
}

void CUserDisplay::Process()
{
    PlaceName.Process();
    OnscnTimer.Process();
    CurrentVehicle.Process();
}
