#include "script.h"
#include "carctrl.h"
#include "garages.h"
#include "pathfind.h"
#include "pickups.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/CutsceneMgr.h"
#include "../Animation/RpAnimBlend.h"
#include "../Audio/AudioEngine.h"
#include "../Buildings/Building.h"
#include "../Collision/ColModel.h"
#include "../Core/Camera.h"
#include "../Core/Fire.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/user.h"
#include "../Event/Events.h"
#include "../FrontEnd/MobileMenu.h"
#include "../FrontEnd/Radar.h"
#include "../FrontEnd/TouchInterface.h"
#include "../FrontEnd/WidgetHelpText.h"
#include "../FrontEnd/hud.h"
#include "../Maths/Maths.h"
#include "../Maths/matrix.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/CivilianPed.h"
#include "../Peds/Ped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedType.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/copped.h"
#include "../Peds/population.h"
#include "../Renderer/2DEffect.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/rubbish.h"
#include "../Renderer/specialfx.h"
#include "../Renderer/sprite2d.h"
#include "../RwStuff/TxdStore.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskCarAccessories.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/Bmx.h"
#include "../Vehicles/Boat.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/MonsterTruck.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/QuadBike.h"
#include "../Vehicles/Trailer.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/explosion.h"
#include <string.h>

// Camera.cpp
extern "C" bool gPlayerPedVisible;
// GameState.cpp
bool SaveGameForPause(eSaveTypes state, char *Scriptname);
extern "C" int missionReplaySetting;
extern "C" int IsOddJob;

Int8 CRunningScript::ProcessCommands800To899(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CVehicle *pVehicle;
    CPed *pPed, *pSecondPed;
    CObject *pObj;
    CPlayerInfo *pPlayer;
    Int32 PlayerSlot;
    CPedGroup *pPedGroup;
    float NewX, NewY, NewZ;
    float MinX, MinY, MinZ;
    float MaxX, MaxY, MaxZ;
    float temp_float;
    Int16 NumberOfEnts;
    Int32 PickupIndex, ActualIndex;
    Int16 GarageIndex;
    Char GarageName[10];
    GxtChar *pString;
    Char TextLabel[10];
    CVector TempCoors;
    CVector PlayerPos;
    ePedType NewPedType;
    UInt32 NewPedOccupation;
    UInt16 Tries;
    Int32 CarPoolIndex, RandomCarIndex;
    CRGBA tempRGBA;
    float fHeading;
    float TargetRotation, RotationStep;
    float RotationDifference1, RotationDifference2;
    float XDest, YDest, ZDest;
    float XDiff, YDiff, ZDiff;
    float XIncrement, YIncrement, ZIncrement;
    float XComponent, YComponent, ZComponent;
    Int32 ModelIndex, ArrayIndex;
    Bool8 ObjectHasCollided;
    CVector BBoxVMin, BBoxVMax;
    CMatrix temp_mat;
    CVector Point1, Point2, Point3, Point4;

    switch (CurrCommand)
    {
    case 801:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            CPedDamageResponseCalculator damageResponseCalculator(NULL, 1000.0f, WEAPONTYPE_SNIPERRIFLE,
                                                                  PED_SPHERE_HEAD, false);
            CEventDamage event(NULL, CTimer::GetTimeInMilliseconds(), WEAPONTYPE_SNIPERRIFLE, PED_SPHERE_HEAD, 0, false,
                               pPed->m_nPedFlags.bInVehicle);
            if (event.AffectsPed(pPed))
                damageResponseCalculator.ComputeDamageResponse(pPed, event.GetDamageResponseData(), true);
            else
                event.GetDamageResponseData().SetDamageCalculated();
            pPed->GetPedIntelligence()->AddEvent(event, false);
        }
        return 0;
    case 803:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            ((CBoat *)pVehicle)->m_nBoatFlags.bLockedToXY = true;
        else
            ((CBoat *)pVehicle)->m_nBoatFlags.bLockedToXY = false;
        return 0;
    case 805:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        TempCoors = pVehicle->GetPosition();
        ScriptParams[0] = gFireManager.StartScriptFire(TempCoors, pVehicle, 0.8f, true, 0, 1);
        StoreParameters(1);
        return 0;
    case 806:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        TempCoors = pPed->GetPosition();
        ScriptParams[0] = gFireManager.StartScriptFire(TempCoors, pPed, 0.8f, true, 0, 1);
        StoreParameters(1);
        return 0;
    case 807:
        CollectParameters(5);
        CarPoolIndex = CPools::GetVehiclePool().GetSize();
        RandomCarIndex = -1;
        while (CarPoolIndex-- && RandomCarIndex == -1)
        {
            pVehicle = CPools::GetVehiclePool().GetSlot(CarPoolIndex);
            if (pVehicle)
            {
                if (pVehicle->GetVehicleAppearance() == APR_CAR || pVehicle->GetVehicleAppearance() == APR_BIKE)
                {
                    if (!pVehicle->GetIsLawEnforcer())
                    {
                        if ((pVehicle->GetModelIndex() == ScriptParams[4] || ScriptParams[4] < 0) &&
                            pVehicle->CanBeDeleted())
                        {
                            if (pVehicle->IsWithinArea(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1],
                                                       *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]))
                            {
                                RandomCarIndex = CPools::GetVehiclePool().GetIndex(pVehicle);
                                pVehicle->SetVehicleCreatedBy(MISSION_VEHICLE, false);
                                if (IsThisAMissionScript)
                                    CTheScripts::MissionCleanUp.AddEntityToList(RandomCarIndex, CLEANUP_CAR);
                            }
                        }
                    }
                }
            }
        }
        ScriptParams[0] = RandomCarIndex;
        StoreParameters(1);
        return 0;
    case 809:
        return 0;
    case 810:
        CollectParameters(1);
        if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
            TheCamera.SetZoomValueFollowPedScript(ScriptParams[0]);
        else if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING)
            TheCamera.SetZoomValueCamStringScript(ScriptParams[0]);
        return 0;
    case 811:
        CollectParameters(6);
        ModelIndex = ScriptParams[0];
        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }
        NewX = *(float *)&ScriptParams[3];
        NewY = *(float *)&ScriptParams[4];
        NewZ = *(float *)&ScriptParams[5];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY) + 0.5f;
        PickupIndex = CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC());
        PickupIndex = CPickups::GenerateNewOne(CVector(NewX, NewY, NewZ), ModelIndex, ScriptParams[1], ScriptParams[2],
                                               0, false, NULL);
        ScriptParams[0] = PickupIndex;
        StoreParameters(1);
        return 0;
    case 812:
        return 0;
    case 816:
        CollectParameters(2);
        if (ScriptParams[1])
            CWorld::Players[ScriptParams[0]].DoesNotGetTired = true;
        else
            CWorld::Players[ScriptParams[0]].DoesNotGetTired = false;
        return 0;
    case 817:
        CollectParameters(2);
        if (ScriptParams[1])
            CWorld::Players[ScriptParams[0]].FastReload = true;
        else
            CWorld::Players[ScriptParams[0]].FastReload = false;
        return 0;
    case 818:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bPedIsBleeding = true;
        else
            pPed->m_nPedFlags.bPedIsBleeding = false;
        return 0;
    case 821:
        CollectParameters(1);
        if (ScriptParams[0])
            CGarages::RespraysAreFree = true;
        else
            CGarages::RespraysAreFree = false;
        return 0;
    case 823:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed == FindPlayerPed(-1))
            gPlayerPedVisible = ScriptParams[1] != 0;
        if (ScriptParams[1])
            pPed->m_nFlags.bIsVisible = true;
        else
            pPed->m_nFlags.bIsVisible = false;
        return 0;
    case 824:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nFlags.bIsVisible = true;
        else
            pVehicle->m_nFlags.bIsVisible = false;
        return 0;
    case 825:
        CollectParameters(11);
        MinX = *(float *)&ScriptParams[0];
        MinY = *(float *)&ScriptParams[1];
        MinZ = *(float *)&ScriptParams[2];
        MaxX = *(float *)&ScriptParams[3];
        MaxY = *(float *)&ScriptParams[4];
        MaxZ = *(float *)&ScriptParams[5];
        if (MinX > MaxX)
        {
            temp_float = MinX;
            MinX = MaxX;
            MaxX = temp_float;
        }
        if (MinY > MaxY)
        {
            temp_float = MinY;
            MinY = MaxY;
            MaxY = temp_float;
        }
        if (MinZ > MaxZ)
        {
            temp_float = MinZ;
            MinZ = MaxZ;
            MaxZ = temp_float;
        }
        CWorld::FindObjectsIntersectingCube(CVector(MinX, MinY, MinZ), CVector(MaxX, MaxY, MaxZ), &NumberOfEnts, 2,
                                            NULL, ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9],
                                            ScriptParams[10]);
        if (NumberOfEnts > 0)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 830:
        if (CTheScripts::NumberOfIntroTextLinesThisFrame < 96)
        {
            CollectParameters(2);
            ReadTextLabelFromScript(TextLabel, 8);
            if (strcasecmp(TextLabel, "SH_BCK"))
            {
                if (!strcasecmp(TextLabel, "LOAD_01") && !CCutsceneMgr::IntroTextIsActiveHack)
                    CCutsceneMgr::IntroTextIsActiveHack = true;
                pString = TheText.Get(TextLabel);
                {
                    float x = *(float *)&ScriptParams[0];
                    float y = *(float *)&ScriptParams[1];
                    float width = 1.0f;
                    float height = 1.0f;

                    CorrectAspect(x, y, width, height);

                    CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtX =
                        x / (RsGlobal.screenWidth / 640.0f);
                    CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtY =
                        y / (RsGlobal.screenHeight / 448.0f);
                }
                strncpy(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextLabel,
                        TextLabel, 8);
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert1 = -1;
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert2 = -1;
                CTheScripts::NumberOfIntroTextLinesThisFrame++;
            }
        }
        return 0;
    case 831:
        CollectParameters(2);
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextXScale =
            *(float *)&ScriptParams[0];
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale =
            *(float *)&ScriptParams[1];
        return 0;
    case 832:
        CollectParameters(4);
        tempRGBA = CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextColor = tempRGBA;
        return 0;
    case 833:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextJustify = true;
        else
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextJustify = false;
        return 0;
    case 834:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextCentre = true;
        else
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextCentre = false;
        return 0;
    case 835:
        CollectParameters(1);
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextWrapX =
            *(float *)&ScriptParams[0];
        return 0;
    case 836:
        CollectParameters(1);
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextCentreSize =
            *(float *)&ScriptParams[0];
        return 0;
    case 837:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextBackgrnd = true;
        else
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextBackgrnd = false;
        return 0;
    case 840:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextProportional = true;
        else
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextProportional = false;
        return 0;
    case 841:
        CollectParameters(1);
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextFontStyle = ScriptParams[0];
        return 0;
    case 845:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        fHeading = pObj->GetHeading() * 180.0f / PI;
        if (fHeading < 0.0f)
            fHeading += 360.0f;
        TargetRotation = *(float *)&ScriptParams[1];
        RotationStep = *(float *)&ScriptParams[2];
        if (fHeading == TargetRotation)
        {
            LatestCmpFlagResult = TRUE;
        }
        else
        {
            RotationDifference1 = TargetRotation - fHeading;
            RotationDifference2 = fHeading - TargetRotation;
            if (RotationDifference1 < 0.0f)
                RotationDifference1 += 360.0f;
            if (RotationDifference2 < 0.0f)
                RotationDifference2 += 360.0f;
            if (RotationDifference1 < RotationDifference2)
            {
                if (RotationDifference1 < RotationStep)
                    temp_float = TargetRotation;
                else
                    temp_float = fHeading + RotationStep;
            }
            else
            {
                if (RotationDifference2 < RotationStep)
                    temp_float = TargetRotation;
                else
                    temp_float = fHeading - RotationStep;
            }
            ObjectHasCollided = FALSE;
            if (ScriptParams[3])
            {
                TempCoors = pObj->GetPosition();
                temp_mat.SetRotateZ(temp_float * PI / 180.0f);
                temp_mat.Translate(TempCoors);
                BBoxVMin = CModelInfo::GetColModel(pObj->GetModelIndex()).GetBoundBox().m_vecMin;
                BBoxVMax = CModelInfo::GetColModel(pObj->GetModelIndex()).GetBoundBox().m_vecMax;
                Point1 = CVector(BBoxVMin.x, BBoxVMin.y, BBoxVMin.z);
                Point2 = CVector(BBoxVMax.x, BBoxVMin.y, BBoxVMax.z);
                Point3 = CVector(BBoxVMax.x, BBoxVMax.y, BBoxVMin.z);
                Point4 = CVector(BBoxVMin.x, BBoxVMax.y, BBoxVMax.z);
                Point1 = temp_mat * Point1;
                Point2 = temp_mat * Point2;
                Point3 = temp_mat * Point3;
                Point4 = temp_mat * Point4;
                MinX = MIN(Point4.x, MIN(Point3.x, MIN(Point2.x, Point1.x)));
                MaxX = MAX(Point4.x, MAX(Point3.x, MAX(Point2.x, Point1.x)));
                MinY = MIN(Point4.y, MIN(Point3.y, MIN(Point2.y, Point1.y)));
                MaxY = MAX(Point4.y, MAX(Point3.y, MAX(Point2.y, Point1.y)));
                CWorld::FindObjectsIntersectingAngledCollisionBox(
                    CModelInfo::GetColModel(pObj->GetModelIndex()).GetBoundBox(), temp_mat, TempCoors, MinX, MinY, MaxX,
                    MaxY, &NumberOfEnts, 2, NULL, false, true, true, false, false);
                if (NumberOfEnts > 0)
                    ObjectHasCollided = TRUE;
            }
            if (ObjectHasCollided)
            {
                LatestCmpFlagResult = TRUE;
            }
            else
            {
                pObj->SetHeading(temp_float * PI / 180.0f);
                pObj->UpdateRwMatrix();
                pObj->UpdateRwFrame();
                LatestCmpFlagResult = FALSE;
                if (temp_float == TargetRotation)
                    LatestCmpFlagResult = TRUE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 846:
        CollectParameters(8);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        TempCoors = pObj->GetPosition();
        XDest = *(float *)&ScriptParams[1];
        YDest = *(float *)&ScriptParams[2];
        ZDest = *(float *)&ScriptParams[3];
        if (TempCoors.x == XDest && TempCoors.y == YDest && TempCoors.z == ZDest)
        {
            LatestCmpFlagResult = TRUE;
        }
        else
        {
            XDiff = TempCoors.x - XDest;
            YDiff = TempCoors.y - YDest;
            ZDiff = TempCoors.z - ZDest;
            XIncrement = *(float *)&ScriptParams[4];
            YIncrement = *(float *)&ScriptParams[5];
            ZIncrement = *(float *)&ScriptParams[6];
            if (XDiff >= 0.0f)
            {
                if (XDiff > XIncrement)
                    TempCoors.x = TempCoors.x - XIncrement;
                else
                    TempCoors.x = XDest;
            }
            else
            {
                XDiff = -XDiff;
                if (XDiff > XIncrement)
                    TempCoors.x = TempCoors.x + XIncrement;
                else
                    TempCoors.x = XDest;
            }
            if (YDiff >= 0.0f)
            {
                if (YDiff > YIncrement)
                    TempCoors.y = TempCoors.y - YIncrement;
                else
                    TempCoors.y = YDest;
            }
            else
            {
                YDiff = -YDiff;
                if (YDiff > YIncrement)
                    TempCoors.y = TempCoors.y + YIncrement;
                else
                    TempCoors.y = YDest;
            }
            if (ZDiff >= 0.0f)
            {
                if (ZDiff > ZIncrement)
                    TempCoors.z = TempCoors.z - ZIncrement;
                else
                    TempCoors.z = ZDest;
            }
            else
            {
                ZDiff = -ZDiff;
                if (ZDiff > ZIncrement)
                    TempCoors.z = TempCoors.z + ZIncrement;
                else
                    TempCoors.z = ZDest;
            }
            ObjectHasCollided = FALSE;
            if (ScriptParams[7])
            {
                temp_mat = pObj->GetMatrix();
                temp_mat.tx = TempCoors.x;
                temp_mat.ty = TempCoors.y;
                temp_mat.tz = TempCoors.z;
                BBoxVMin = CModelInfo::GetColModel(pObj->GetModelIndex()).GetBoundBox().m_vecMin;
                BBoxVMax = CModelInfo::GetColModel(pObj->GetModelIndex()).GetBoundBox().m_vecMax;
                Point1 = CVector(BBoxVMin.x, BBoxVMin.y, BBoxVMin.z);
                Point2 = CVector(BBoxVMax.x, BBoxVMin.y, BBoxVMax.z);
                Point3 = CVector(BBoxVMax.x, BBoxVMax.y, BBoxVMin.z);
                Point4 = CVector(BBoxVMin.x, BBoxVMax.y, BBoxVMax.z);
                Point1 = temp_mat * Point1;
                Point2 = temp_mat * Point2;
                Point3 = temp_mat * Point3;
                Point4 = temp_mat * Point4;
                MinX = MIN(Point4.x, MIN(Point3.x, MIN(Point2.x, Point1.x)));
                MaxX = MAX(Point4.x, MAX(Point3.x, MAX(Point2.x, Point1.x)));
                MinY = MIN(Point4.y, MIN(Point3.y, MIN(Point2.y, Point1.y)));
                MaxY = MAX(Point4.y, MAX(Point3.y, MAX(Point2.y, Point1.y)));
                CWorld::FindObjectsIntersectingAngledCollisionBox(
                    CModelInfo::GetColModel(pObj->GetModelIndex()).GetBoundBox(), temp_mat, TempCoors, MinX, MinY, MaxX,
                    MaxY, &NumberOfEnts, 2, NULL, false, true, true, false, false);
                if (NumberOfEnts > 0)
                    ObjectHasCollided = TRUE;
            }
            if (ObjectHasCollided)
            {
                LatestCmpFlagResult = TRUE;
            }
            else
            {
                // Built from the components, not copied: a copy is a temporary that SROA promotes as three more
                // single-block allocas, which flips the order of case 886's loop phis (docs/symptoms/mem2reg-phi-order.md)
                pObj->Teleport(CVector(TempCoors.x, TempCoors.y, TempCoors.z), false);
                if (TempCoors.x == XDest && TempCoors.y == YDest && TempCoors.z == ZDest)
                    LatestCmpFlagResult = TRUE;
                else
                    LatestCmpFlagResult = FALSE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 847:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed && pPed->GetCharCreatedBy() == MISSION_CHAR)
        {
            if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
            {
                CTheScripts::RemoveThisPed(pPed);
            }
            else
            {
                pPed->SetCharCreatedBy(RANDOM_CHAR);
                pPedGroup = CPedGroups::GetPedsGroup(pPed);
                if (pPedGroup)
                {
                    if (pPedGroup->GetGroupMembership()->IsFollower(pPed))
                        pPedGroup->GetGroupMembership()->RemoveMember(pPed);
                }
                CPopulation::ms_nTotalMissionPeds--;
                pPed->m_nPedFlags.bFadeOut = true;
                CWorld::RemoveReferencesToDeletedObject(pPed);
            }
        }
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 848:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->SetStayInSamePlaceFlag(true);
        else
            pPed->SetStayInSamePlaceFlag(false);
        return 0;
    case 854:
        CollectParameters(7);
        MinX = *(float *)&ScriptParams[1];
        MinY = *(float *)&ScriptParams[2];
        MinZ = *(float *)&ScriptParams[3];
        MaxX = *(float *)&ScriptParams[4];
        MaxY = *(float *)&ScriptParams[5];
        MaxZ = *(float *)&ScriptParams[6];
        if (MinX > MaxX)
        {
            temp_float = MinX;
            MinX = MaxX;
            MaxX = temp_float;
        }
        if (MinY > MaxY)
        {
            temp_float = MinY;
            MinY = MaxY;
            MaxY = temp_float;
        }
        if (MinZ > MaxZ)
        {
            temp_float = MinZ;
            MinZ = MaxZ;
            MaxZ = temp_float;
        }
        LatestCmpFlagResult = CExplosion::TestForExplosionInArea(ScriptParams[0], MinX, MaxX, MinY, MaxY, MinZ, MaxZ);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 860:
        CollectParameters(5);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        CPhysical::PlacePhysicalRelativeToOtherPhysical(
            pVehicle, pObj,
            CVector(*(float *)&ScriptParams[2], *(float *)&ScriptParams[3], *(float *)&ScriptParams[4]));
        return 0;
    case 861:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        {
            CPlayerPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].pPed;
            if (ScriptParams[1])
            {
                pObj->SetObjectTargettable(TRUE);
            }
            else
            {
                pObj->SetObjectTargettable(FALSE);
                if (pPlayerPed->GetWeaponLockOnTarget() == pObj)
                    pPlayerPed->SetWeaponLockOnTarget(NULL);
            }
        }
        return 0;
    case 863:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nArmour += ScriptParams[1];
        if (pPed->IsPlayer())
        {
            PlayerSlot = CWorld::FindPlayerSlotWithPedPointer(pPed);
            pPed->m_nArmour = MIN(pPed->m_nArmour, CWorld::Players[PlayerSlot].MaxArmour);
        }
        else
        {
            pPed->m_nArmour = MIN(pPed->m_nArmour, 100.0f);
        }
        pPed->m_nArmour = MAX(pPed->m_nArmour, 0.0f);
        return 0;
    case 864:
        ReadTextLabelFromScript(GarageName, 8);
        GarageIndex = CGarages::FindGarageIndex(GarageName);
        if (GarageIndex >= 0)
            CGarages::aGarages[GarageIndex].OpenThisGarage();
        return 0;
    case 865:
        ReadTextLabelFromScript(GarageName, 8);
        GarageIndex = CGarages::FindGarageIndex(GarageName);
        if (GarageIndex >= 0)
            CGarages::aGarages[GarageIndex].CloseThisGarage();
        return 0;
    case 866:
        CollectParameters(4);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        pPed->GetPedIntelligence()->FlushImmediately(true);
        NewZ += pPed->GetDistanceFromCentreOfMassToBaseOfModel();
        pPed->Teleport(CVector(NewX, NewY, NewZ), false);
        CTheScripts::ClearSpaceForMissionEntity(CVector(NewX, NewY, NewZ), pPed);
        return 0;
    case 867:
        CollectParameters(6);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        {
            Int16 NumOfEntities;
            CEntity *pEntityArray[16];
            CEntity *pClosestObj;
            float ClosestDist;
            CVector ObjPos, DiffVector;
            float Radius;
            UInt16 loop;
            float ObjDistance;

            Radius = *(float *)&ScriptParams[3];
            ModelIndex = ScriptParams[4];
            if (ModelIndex < 0)
            {
                ArrayIndex = -ModelIndex;
                ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
            }
            CWorld::FindObjectsOfTypeInRange(ModelIndex, CVector(NewX, NewY, NewZ), Radius, true, &NumOfEntities, 16,
                                             pEntityArray, true, false, false, true, true);
            if (NumOfEntities == 0)
                CWorld::FindLodOfTypeInRange(ModelIndex, CVector(NewX, NewY, NewZ), Radius, true, &NumOfEntities, 16,
                                             pEntityArray);
            ClosestDist = Radius * 2.0f;
            pClosestObj = NULL;
            for (loop = 0; loop < NumOfEntities; loop++)
            {
                ObjPos = pEntityArray[loop]->GetPosition();
                DiffVector = ObjPos - CVector(NewX, NewY, NewZ);
                ObjDistance = DiffVector.Magnitude();
                if (ObjDistance < ClosestDist)
                {
                    ClosestDist = ObjDistance;
                    pClosestObj = pEntityArray[loop];
                }
            }
            if (pClosestObj)
            {
                if (ScriptParams[5])
                {
                    pClosestObj->m_nFlags.bUsesCollision = true;
                    pClosestObj->m_nFlags.bIsVisible = true;
                    CTheScripts::AddToInvisibilitySwapArray(pClosestObj, true);
                }
                else
                {
                    pClosestObj->m_nFlags.bUsesCollision = false;
                    pClosestObj->m_nFlags.bIsVisible = false;
                    CTheScripts::AddToInvisibilitySwapArray(pClosestObj, false);
                }
            }
        }
        return 0;
    case 868:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pSecondPed = CPools::GetPedPool().GetAt(ScriptParams[1]);
        UpdateCompareFlag(pPed->OurPedCanSeeThisEntity(pSecondPed, true));
        return 0;
    case 870:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pObj->IsObjectDamaged());
        return 0;
    case 874:
        CollectParameters(2);
        {
            const int iPedID = ScriptParams[0];
            const int iVehicleID = ScriptParams[1];
            pPed = CPools::GetPedPool().GetAt(iPedID);
            pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
            pPed->GetPedIntelligence()->FlushImmediately(false);
            CTaskSimpleCarSetPedInAsDriver task(pVehicle, NULL);
            task.SetIsWarpingPedIntoCar();
            task.ProcessPed(pPed);
        }
        return 0;
    case 877:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(4);
        CMessages::AddBigMessageWithNumber(pString, ScriptParams[2], ScriptParams[3] - 1, ScriptParams[0],
                                           ScriptParams[1], -1, -1, -1, -1);
        return 0;
    case 883:
        TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
        return 0;
    case 886:
        CollectParameters(3);
        Tries = 0;
        NewPedType = PEDTYPE_COP;
        while ((NewPedType != PEDTYPE_CIVMALE) && (NewPedType != PEDTYPE_CIVFEMALE) && (Tries < 5))
        {
            NewPedOccupation =
                CPopulation::ChooseCivilianOccupation(false, false, -1, -1, -1, false, false, false, NULL);
            if (CModelInfo::GetModelInfo(NewPedOccupation)->GetRwObject())
                NewPedType = ((CPedModelInfo *)CModelInfo::GetModelInfo(NewPedOccupation))->GetDefaultPedType();
            Tries++;
        }
        if (!CModelInfo::GetModelInfo(NewPedOccupation)->GetRwObject())
        {
            NewPedOccupation = 7;
            NewPedType = ((CPedModelInfo *)CModelInfo::GetModelInfo(NewPedOccupation))->GetDefaultPedType();
        }
        pPed = new CCivilianPed(NewPedType, NewPedOccupation);
        pPed->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
        pPed->SetCharCreatedBy(MISSION_CHAR);
        pPed->m_nPedFlags.bAllowMedicsToReviveMe = false;
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        NewZ += 1.0f;
        TempCoors = CVector(NewX, NewY, NewZ);
        pPed->SetPosition(TempCoors);
        pPed->SetOrientation(0.0f, 0.0f, 0.0f);
        CTheScripts::ClearSpaceForMissionEntity(TempCoors, pPed);
        if (IsThisAMissionScript)
            pPed->m_nFlags.bIsStaticWaitingForCollision = true;
        CWorld::Add(pPed);
        CPopulation::ms_nTotalMissionPeds++;
        ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 894:
        return 0;
    case 897:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        pObj->SetMoveSpeed(NewX / 50.0f, NewY / 50.0f, NewZ / 50.0f);
        return 0;
    case 898:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pObj->m_nFlags.bUsesCollision = true;
        else
            pObj->m_nFlags.bUsesCollision = false;
        return 0;
    case 899:
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands900To999(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CObject *pObj;
    CPed *pPed;
    CVehicle *pVehicle;
    CPlayerInfo *pPlayer;
    CVector TempCoors, Diff;
    CAnimBlendAssociation *pAnim;
    Char AnimName[24];
    GxtChar *pString, *pString2;
    Char TextLabel[10];
    Char FileName[50];
    UInt8 CharLoop;
    float NewX, NewY, NewZ;
    float Radius;
    float NewHeading;
    Int16 GarageIndex;
    Char GarageName[10];
    CNodeAddress ResultNode;
    CVector CurrentObjectSpeed;
    float CentreX, CentreY, CentreZ;
    float Width, Height, Depth;
    float MinX, MinY, MinZ;
    float MaxX, MaxY, MaxZ;
    float temp_float;
    Int16 NumberOfEnts;
    float XComponent, YComponent, ZComponent;
    Int32 ModelIndex, ArrayIndex;
    Int32 NewModelIndex, NewArrayIndex;
    Int32 SphereIndex, ActualIndex;
    Int32 BlipIndex;
    Int32 txdIndex;

    switch (CurrCommand)
    {
    case 900:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        ReadTextLabelFromScript(TextLabel, 8);
        pString2 = TheText.Get(TextLabel);
        CollectParameters(2);
        CMessages::AddMessageJumpQWithString(pString, ScriptParams[0], ScriptParams[1], pString2,
                                             CTheScripts::bAddNextMessageToPreviousBriefs);
        CTheScripts::bAddNextMessageToPreviousBriefs = TRUE;
        return 0;
    case 906:
        CollectParameters(6);
        CentreX = *(float *)&ScriptParams[0];
        CentreY = *(float *)&ScriptParams[1];
        CentreZ = *(float *)&ScriptParams[2];
        Width = *(float *)&ScriptParams[3];
        Height = *(float *)&ScriptParams[4];
        Depth = *(float *)&ScriptParams[5];
        MinX = CentreX - Width;
        MaxX = CentreX + Width;
        MinY = CentreY - Height;
        MaxY = CentreY + Height;
        MinZ = CentreZ - Depth;
        MaxZ = CentreZ + Depth;
        if (MinX > MaxX)
        {
            temp_float = MinX;
            MinX = MaxX;
            MaxX = temp_float;
        }
        if (MinY > MaxY)
        {
            temp_float = MinY;
            MinY = MaxY;
            MaxY = temp_float;
        }
        if (MinZ > MaxZ)
        {
            temp_float = MinZ;
            MinZ = MaxZ;
            MaxZ = temp_float;
        }
        CWorld::FindMissionEntitiesIntersectingCube(CVector(MinX, MinY, MinZ), CVector(MaxX, MaxY, MaxZ), &NumberOfEnts,
                                                    2, NULL, true, true, true);
        if (NumberOfEnts > 0)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 907:
        CTimer::Suspend();
        CStreaming::LoadAllRequestedModels(false);
        CTimer::Resume();
        return 0;
    case 908:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        CurrentObjectSpeed = pObj->GetMoveSpeed();
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        CurrentObjectSpeed.x += NewX / 50.0f;
        CurrentObjectSpeed.y += NewY / 50.0f;
        CurrentObjectSpeed.z += NewZ / 50.0f;
        pObj->SetMoveSpeed(CurrentObjectSpeed);
        return 0;
    case 909:
        CollectParameters(9);
        if (CPad::GetPad(0)->bStopRhythmSprites == FALSE)
        {
            CentreX = *(float *)&ScriptParams[1];
            CentreY = *(float *)&ScriptParams[2];
            Width = *(float *)&ScriptParams[3] * 0.5f;
            Height = *(float *)&ScriptParams[4] * 0.5f;
            CorrectAspect(CentreX, CentreY, Width, Height);
            MinX = CentreX - Width;
            MaxX = CentreX + Width;
            MinY = CentreY - Height;
            MaxY = CentreY + Height;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].eWindowType =
                WINDOW_SPRITE_NO_ROTATION;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptSpriteIndex =
                ScriptParams[0] - 1;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMinX = MinX;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMinY = MinY;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMaxX = MaxX;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMaxY = MaxY;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectRotation = 0.0f;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectColour =
                CRGBA(ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8]);
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].pTitle[0] = '\0';
            CTheScripts::NumberOfIntroRectanglesThisFrame++;
        }
        return 0;
    case 910:
        CollectParameters(8);
        CentreX = *(float *)&ScriptParams[0];
        CentreY = *(float *)&ScriptParams[1];
        Width = *(float *)&ScriptParams[2] * 0.5f;
        Height = *(float *)&ScriptParams[3] * 0.5f;
        CorrectAspect(CentreX, CentreY, Width, Height);
        MinX = CentreX - Width;
        MaxX = CentreX + Width;
        MinY = CentreY - Height;
        MaxY = CentreY + Height;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].eWindowType = WINDOW_SOLID_COLOUR;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptSpriteIndex = -1;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMinX = MinX;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMinY = MinY;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMaxX = MaxX;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMaxY = MaxY;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectRotation = 0.0f;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectColour =
            CRGBA(ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7]);
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].pTitle[0] = '\0';
        CTheScripts::NumberOfIntroRectanglesThisFrame++;
        return 0;
    case 911:
        CollectParameters(1);
        ReadTextLabelFromScript(FileName, 15);
        for (CharLoop = 0; CharLoop < 15; CharLoop++)
        {
            if (FileName[CharLoop] >= 'A' && FileName[CharLoop] <= 'Z')
                FileName[CharLoop] += 'a' - 'A';
        }
        {
            RwTexDictionary *pTxd;

            txdIndex = CTxdStore::FindTxdSlot("script");
            CTxdStore::PushCurrentTxd();
            CTxdStore::SetCurrentTxd(txdIndex, NULL);
            CTheScripts::ScriptSprites[ScriptParams[0] - 1].SetTexture(FileName);
            CTxdStore::PopCurrentTxd();
        }
        return 0;
    case 912:
        ReadTextLabelFromScript(TextLabel, 8);
        strcpy(FileName, "models\\txd\\");
        strncpy(&FileName[11], TextLabel, 8);
        strcat(FileName, ".txd");
        txdIndex = CTxdStore::FindTxdSlot("script");
        if (txdIndex == -1)
            txdIndex = CTxdStore::AddTxdSlot("script", "txd", false);
        CTxdStore::LoadTxd(txdIndex, FileName);
        CTxdStore::AddRef(txdIndex);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(1, CLEANUP_TEXTURE_DICTIONARY);
        return 0;
    case 913:
        CTheScripts::RemoveScriptTextureDictionary();
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(1, CLEANUP_TEXTURE_DICTIONARY);
        return 0;
    case 914:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            if (pObj->m_nFlags.bIsStatic)
            {
                pObj->SetIsStatic(false);
                pObj->AddToMovingList();
            }
        }
        else
        {
            if (!pObj->m_nFlags.bIsStatic)
            {
                pObj->SetIsStatic(true);
                pObj->RemoveFromMovingList();
            }
        }
        return 0;
    case 915:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(AnimName, 24);
        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, AnimName);
        CollectParameters(1);
        if (pAnim)
            pAnim->SetSpeed(*(float *)&ScriptParams[0]);
        return 0;
    case 916:
        CollectParameters(1);
        if (ScriptParams[0] == 1 || ScriptParams[0] == 2)
        {
            AudioEngine.PreloadBeatTrack(ScriptParams[0] + 10);
            AudioEngine.PlayPreloadedBeatTrack(true);
        }
        return 0;
    case 917:
        CollectParameters(5);
        CentreX = *(float *)&ScriptParams[0];
        CentreY = *(float *)&ScriptParams[1];
        CentreZ = *(float *)&ScriptParams[2];
        if (CentreZ <= -100.0f)
            CentreZ = CWorld::FindGroundZForCoord(CentreX, CentreY);
        CWorld::ClearExcitingStuffFromArea(CVector(CentreX, CentreY, CentreZ), *(float *)&ScriptParams[3],
                                           ScriptParams[4]);
        return 0;
    case 918:
        CollectParameters(1);
        if (ScriptParams[0])
            CUserDisplay::OnscnTimer.FreezeTimers = true;
        else
            CUserDisplay::OnscnTimer.FreezeTimers = false;
        return 0;
    case 919:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nVehicleFlags.bSirenOrAlarm = true;
        else
            pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
        return 0;
    case 924:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
        {
            if (ScriptParams[1])
                ((CAutomobile *)pVehicle)->m_nAutomobileFlags.bWaterTight = true;
            else
                ((CAutomobile *)pVehicle)->m_nAutomobileFlags.bWaterTight = false;
        }
        else if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
        {
            if (ScriptParams[1])
                ((CBike *)pVehicle)->m_nBikeFlags.bWaterTight = true;
            else
                ((CBike *)pVehicle)->m_nBikeFlags.bWaterTight = false;
        }
        return 0;
    case 926:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bDontDragMeOutCar = true;
        else
            pPed->m_nPedFlags.bDontDragMeOutCar = false;
        return 0;
    case 927:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        TempCoors = pVehicle->GetPosition();
        Diff = TempCoors - CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], 0.0f);
        NewHeading = CGeneral::GetATanOfXY(Diff.x, Diff.y);
        NewHeading += HALFPI;
        if (NewHeading > TWOPI)
            NewHeading -= TWOPI;
        pVehicle->SetHeading(NewHeading);
        return 0;
    case 929:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        TempCoors = CVector(NewX, NewY, NewZ);
        C3dMarkers::PlaceMarkerSet((u_native)this + (u_native)PCPointer, MARKER3D_CYLINDER2, TempCoors,
                                   *(float *)&ScriptParams[3], COLMISSIONMARKER.red, COLMISSIONMARKER.green,
                                   COLMISSIONMARKER.blue, 228, 2048, 0.1f, 0);
        return 0;
    case 930:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->GetStatus() == STATUS_SIMPLE && ScriptParams[1] != STATUS_SIMPLE)
            CCarCtrl::SwitchVehicleToRealPhysics(pVehicle);
        pVehicle->SetStatus(ScriptParams[1]);
        return 0;
    case 931:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(!CPedType::IsFemaleType(pPed->GetPedType()));
        return 0;
    case 932:
        ReadTextLabelFromScript(FileName, 8);
        for (CharLoop = 0; CharLoop < 8; CharLoop++)
        {
            if (FileName[CharLoop] >= 'A' && FileName[CharLoop] <= 'Z')
                FileName[CharLoop] += 'a' - 'A';
        }
        strncpy(ScriptName, FileName, 8);
        if (!strcmp(ScriptName, "copcar") || !strcmp(ScriptName, "ambulan") || !strcmp(ScriptName, "firetru") ||
            !strcmp(ScriptName, "stunt") || !strcmp(ScriptName, "ram_2p") || !strcmp(ScriptName, "bike_2p") ||
            !strcmp(ScriptName, "cars_2p") || !strcmp(ScriptName, "heli_2p") || !strcmp(ScriptName, "peds_2p"))
            IsOddJob = 1;
        if (IsThisAMissionScript && !bIsThisAStreamedScript && CTheScripts::IsPlayerOnAMission() && !IsOddJob)
        {
            missionReplaySetting = 1;
            SaveGameForPause(eStartmissionSave, ScriptName);
        }
        return 0;
    case 935:
    case 936:
        CollectParameters(1);
        return 0;
    case 937:
        return 0;
    case 938:
        CollectParameters(3);
        return 0;
    case 939:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nVehicleFlags.bTakeLessDamage = true;
        else
            pVehicle->m_nVehicleFlags.bTakeLessDamage = false;
        return 0;
    case 941:
        CollectParameters(1);
        if (ScriptParams[0])
            CRubbish::SetVisibility(true);
        else
            CRubbish::SetVisibility(false);
        return 0;
    case 943:
        CollectParameters(1);
        if (ScriptParams[0])
            CStreaming::EnableStreaming();
        else
            CStreaming::DisableStreaming();
        return 0;
    case 944:
        ReadTextLabelFromScript(GarageName, 8);
        GarageIndex = CGarages::FindGarageIndex(GarageName);
        if (GarageIndex >= 0)
        {
            if (CGarages::IsGarageOpen(GarageIndex))
                LatestCmpFlagResult = TRUE;
            else
                LatestCmpFlagResult = FALSE;
        }
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 945:
        ReadTextLabelFromScript(GarageName, 8);
        GarageIndex = CGarages::FindGarageIndex(GarageName);
        if (GarageIndex >= 0)
        {
            if (CGarages::IsGarageClosed(GarageIndex))
                LatestCmpFlagResult = TRUE;
            else
                LatestCmpFlagResult = FALSE;
        }
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 950:
        CollectParameters(6);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        {
            Int16 NumOfEntities;
            CEntity *pEntityArray[16];
            CEntity *pClosestObj;
            float ClosestDist;
            CVector ObjPos, DiffVector;
            float Radius;
            UInt16 loop;
            float ObjDistance;

            Radius = *(float *)&ScriptParams[3];
            ModelIndex = ScriptParams[4];
            if (ModelIndex < 0)
            {
                ArrayIndex = -ModelIndex;
                ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
            }
            NewModelIndex = ScriptParams[5];
            if (NewModelIndex < 0)
            {
                NewArrayIndex = -NewModelIndex;
                NewModelIndex = CTheScripts::UsedObjectArray[NewArrayIndex].Index;
            }
            CWorld::FindObjectsOfTypeInRange(ModelIndex, CVector(NewX, NewY, NewZ), Radius, true, &NumOfEntities, 16,
                                             pEntityArray, true, false, false, false, false);
            ClosestDist = Radius * 2.0f;
            pClosestObj = NULL;
            for (loop = 0; loop < NumOfEntities; loop++)
            {
                ObjPos = pEntityArray[loop]->GetPosition();
                DiffVector = ObjPos - CVector(NewX, NewY, NewZ);
                ObjDistance = DiffVector.Magnitude();
                if (ObjDistance < ClosestDist)
                {
                    ClosestDist = ObjDistance;
                    pClosestObj = pEntityArray[loop];
                }
            }
            if (pClosestObj)
            {
                ((CBuilding *)pClosestObj)->ReplaceWithNewModel(NewModelIndex);
                CTheScripts::AddToBuildingSwapArray((CBuilding *)pClosestObj, ModelIndex, NewModelIndex);
            }
        }
        return 0;
    case 951:
        CollectParameters(1);
        if (ScriptParams[0])
            CWorld::bProcessCutsceneOnly = FALSE;
        else
            CWorld::bProcessCutsceneOnly = TRUE;
        return 0;
    case 952:
        break;
    case 954:
        CollectParameters(6);
        MinX = *(float *)&ScriptParams[0];
        MinY = *(float *)&ScriptParams[1];
        MinZ = *(float *)&ScriptParams[2];
        MaxX = *(float *)&ScriptParams[3];
        MaxY = *(float *)&ScriptParams[4];
        MaxZ = *(float *)&ScriptParams[5];
        if (MinX > MaxX)
        {
            temp_float = MinX;
            MinX = MaxX;
            MaxX = temp_float;
        }
        if (MinY > MaxY)
        {
            temp_float = MinY;
            MinY = MaxY;
            MaxY = temp_float;
        }
        if (MinZ > MaxZ)
        {
            temp_float = MinZ;
            MinZ = MaxZ;
            MaxZ = temp_float;
        }
        CWorld::ClearCarsFromArea(MinX, MinY, MinZ, MaxX, MaxY, MaxZ);
        return 0;
    case 956:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        TempCoors = CVector(NewX, NewY, NewZ);
        Radius = *(float *)&ScriptParams[3];
        SphereIndex = CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 0);
        ScriptParams[0] = CTheScripts::AddScriptSphere((u_native)this + (u_native)PCPointer, TempCoors, Radius);
        StoreParameters(1);
        return 0;
    case 957:
        CollectParameters(1);
        CTheScripts::RemoveScriptSphere(ScriptParams[0]);
        return 0;
    case 959:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (ScriptParams[1])
        {
            pPlayer->pPed->GetPlayerWanted()->m_EverybodyBackOff = true;
            CWorld::StopAllLawEnforcersInTheirTracks();
        }
        else
        {
            pPlayer->pPed->GetPlayerWanted()->m_EverybodyBackOff = false;
        }
        return 0;
    case 960:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle = pPed->m_pMyVehicle;
        else
            pVehicle = NULL;
        ScriptParams[0] = CPools::GetVehiclePool().GetIndex(pVehicle);
        StoreParameters(1);
        return 0;
    case 963:
    {
        UInt16 VarIndex = GetIndexOfGlobalVariable();
        Bool Countdown;

        CollectParameters(1);
        Countdown = ScriptParams[0] != 0;
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CUserDisplay::OnscnTimer.AddClock(VarIndex, TextLabel, Countdown);
        return 0;
    }
    case 964:
    {
        UInt16 VarIndex = GetIndexOfGlobalVariable();

        CollectParameters(1);
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CUserDisplay::OnscnTimer.AddCounter(VarIndex, ScriptParams[0], TextLabel, 0);
        return 0;
    }
    case 965:
        CollectParameters(4);
        if (CCarCtrl::NumRandomCars < 45)
        {
            Int32 RandomModel;
            CVehicle *pNewVehicle;

            RandomModel = CPopulation::m_AppropriateLoadedCars.PickRandomCar(false, true);
            if (RandomModel != -1)
            {
                switch (((CVehicleModelInfo *)CModelInfo::GetModelInfo(RandomModel))->GetVehicleClass())
                {
                case VEHICLE_TYPE_MONSTERTRUCK:
                    pNewVehicle = new CMonsterTruck(RandomModel, 1);
                    break;
                case VEHICLE_TYPE_QUADBIKE:
                    pNewVehicle = new CQuadBike(RandomModel, 1);
                    break;
                case VEHICLE_TYPE_HELI:
                    pNewVehicle = new CHeli(RandomModel, 1);
                    break;
                case VEHICLE_TYPE_PLANE:
                    pNewVehicle = new CPlane(RandomModel, 1);
                    break;
                case VEHICLE_TYPE_BIKE:
                    pNewVehicle = new CBike(RandomModel, 1);
                    ((CBike *)pNewVehicle)->m_nBikeFlags.bOnSideStand = true;
                    break;
                case VEHICLE_TYPE_BMX:
                    pNewVehicle = new CBmx(RandomModel, 1);
                    ((CBike *)pNewVehicle)->m_nBikeFlags.bOnSideStand = true;
                    break;
                case VEHICLE_TYPE_TRAILER:
                    pNewVehicle = new CTrailer(RandomModel, 1);
                    break;
                default:
                    pNewVehicle = new CAutomobile(RandomModel, 1, true);
                    break;
                }
                NewX = *(float *)&ScriptParams[0];
                NewY = *(float *)&ScriptParams[1];
                NewZ = *(float *)&ScriptParams[2];
                NewZ += pNewVehicle->GetHeightAboveRoad();
                TempCoors = CVector(NewX, NewY, NewZ);
                pNewVehicle->SetPosition(TempCoors);
                pNewVehicle->SetHeading(*(float *)&ScriptParams[3] * PI / 180.0f);
                CTheScripts::ClearSpaceForMissionEntity(TempCoors, pNewVehicle);
                pNewVehicle->SetStatus(STATUS_ABANDONED);
                pNewVehicle->m_nVehicleFlags.bIsLocked = false;
                pNewVehicle->m_nVehicleFlags.bIsCarParkVehicle = true;
                CCarCtrl::JoinCarWithRoadSystem(pNewVehicle);
                pNewVehicle->AutoPilot.SetMission(MISSION_NONE);
                pNewVehicle->AutoPilot.TempAction = TEMPACT_NONE;
                pNewVehicle->AutoPilot.DrivingMode = DRIVINGMODE_STOPFORCARS;
                pNewVehicle->AutoPilot.ActualSpeed = 9.0f;
                pNewVehicle->AutoPilot.CruiseSpeed = 9;
                pNewVehicle->AutoPilot.OldLane = 0;
                pNewVehicle->AutoPilot.NewLane = 0;
                pNewVehicle->m_nVehicleFlags.bEngineOn = false;
                CWorld::Add(pNewVehicle);
            }
        }
        return 0;
    case 967:
        CollectParameters(1);
        FindPlayerWanted(-1)->m_fMultiplier = *(float *)&ScriptParams[0];
        return 0;
    case 968:
        TheCamera.SetCameraDirectlyInFrontForFollowPed_CamOnAString();
        return 0;
    case 969:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pVehicle->m_nVehicleFlags.bIsDamaged);
        return 0;
    case 970:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (pObj)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 971:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        CTimer::Stop();
        CStreaming::LoadScene(CVector(NewX, NewY, NewZ));
        CTimer::Update();
        return 0;
    case 972:
        CollectParameters(3);
        CTheScripts::StuckCars.AddCarToCheck(ScriptParams[0], *(float *)&ScriptParams[1], ScriptParams[2], 0, 0, 0, 0,
                                             0);
        return 0;
    case 973:
        CollectParameters(1);
        CTheScripts::StuckCars.RemoveCarFromCheck(ScriptParams[0]);
        return 0;
    case 974:
        CollectParameters(1);
        if (CTheScripts::StuckCars.HasCarBeenStuckForAWhile(ScriptParams[0]))
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 975:
        CollectParameters(2);
        AudioEngine.PreloadMissionAudio(ScriptParams[0] - 1, ScriptParams[1]);
        return 0;
    case 976:
        CollectParameters(1);
        if (AudioEngine.GetMissionAudioLoadingStatus(ScriptParams[0] - 1) == 1)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 977:
        CollectParameters(1);
        AudioEngine.PlayLoadedMissionAudio(ScriptParams[0] - 1);
        return 0;
    case 978:
        CollectParameters(1);
        if (AudioEngine.IsMissionAudioSampleFinished(ScriptParams[0] - 1))
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 979:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        ResultNode =
            ThePaths.FindNodeClosestToCoors(CVector(NewX, NewY, NewZ), 0, 999999.9f, false, true, false, false, false);
        {
            bool bSuccess;
            CVector Temp = ThePaths.FindNodeCoorsForScript(ResultNode, &bSuccess);

            if (bSuccess)
            {
                *(float *)&ScriptParams[0] = Temp.x;
                *(float *)&ScriptParams[1] = Temp.y;
                *(float *)&ScriptParams[2] = Temp.z;
                NewHeading = ThePaths.FindNodeOrientationForCarPlacement(ResultNode);
                LatestCmpFlagResult = TRUE;
            }
            else
            {
                *(float *)&ScriptParams[0] = 0.0f;
                *(float *)&ScriptParams[1] = 0.0f;
                *(float *)&ScriptParams[2] = 0.0f;
                NewHeading = 0.0f;
                LatestCmpFlagResult = FALSE;
            }
            ScriptParams[3] = *(Int32 *)&NewHeading;
            StoreParameters(4);
            UpdateCompareFlag(LatestCmpFlagResult);
        }
        return 0;
    case 980:
        return 0;
    case 981:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CMessages::ClearThisPrint(pString);
        return 0;
    case 982:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CMessages::ClearThisBigPrint(pString);
        return 0;
    case 983:
        CollectParameters(4);
        {
            CVector vPosition;
            vPosition.x = *(float *)&ScriptParams[1];
            vPosition.y = *(float *)&ScriptParams[2];
            vPosition.z = *(float *)&ScriptParams[3];

            AudioEngine.SetMissionAudioPosition(ScriptParams[0] - 1, vPosition);
        }
        return 0;
    case 984:
        if (FindPlayerPed(-1) && !FindPlayerPed(-1)->m_nPedFlags.bInVehicle)
        {
            gMobileMenu.InitForSave();
            FindPlayerPed(-1)->SetMoveSpeed(0.0f, 0.0f, 0.0f);
            FindPlayerPed(-1)->SetTurnSpeed(0.0f, 0.0f, 0.0f);
        }
        return 0;
    case 985:
        UpdateCompareFlag(!gMobileMenu.IsActive());
        return 0;
    case 986:
        return 0;
    case 988:
        CollectParameters(1);
        ActualIndex = CPickups::GetActualPickupIndex(ScriptParams[0]);
        BlipIndex = CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC());
        BlipIndex = CRadar::SetEntityBlip(BLIPTYPE_PICKUP, ScriptParams[0], 6, BLIPDISPLAY_BOTH, ScriptName);
        CRadar::ChangeBlipScale(BlipIndex, 3);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 990:
        CollectParameters(1);
        CPopulation::PedDensityMultiplier = *(float *)&ScriptParams[0];
        return 0;
    case 991:
        return 0;
    case 992:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextBeforeFade = true;
        else
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextBeforeFade = false;
        return 0;
    case 993:
        return 0;
    case 995:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectBeforeFade = true;
        else
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectBeforeFade = false;
        return 0;
    case 996:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextRightJustify = true;
        else
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextRightJustify = false;
        return 0;
    case 997:
        ReadTextLabelFromScript(TextLabel, 8);
        if (strcmp("HELP_42", TextLabel) == 0)
        {
            CPad::GetPad(0)->bSetSteeringMode = TRUE;
            return 0;
        }
        pString = TheText.Get(TextLabel);
        if (CTheScripts::bDisplayNonMiniGameHelpMessages || bIsThisAMiniGameScript || !CTheScripts::bMiniGameInProgress)
        {
            CHud::SetHelpMessage(TextLabel, pString, false, false, false, 0);
            if (CTheScripts::bAddNextMessageToPreviousBriefs)
                CMessages::AddToPreviousBriefArray(TextLabel, pString, -1, -1, -1, -1, -1, -1, NULL);
        }
        CTheScripts::bAddNextMessageToPreviousBriefs = TRUE;
        return 0;
    case 998:
    {
        if (CTheScripts::pActiveScripts && !strcmp(CTheScripts::pActiveScripts->ScriptName, "strap3"))
        {
            return 0;
        }

        if (CWidgetHelpText *pHelpText =
                (CWidgetHelpText *)CTouchInterface::GetWidget(CTouchInterface::WIDGET_HELP_TEXT))
        {
            if (CTheScripts::pActiveScripts && !strcmp(CTheScripts::pActiveScripts->ScriptName, "heist9"))
            {
                if (pHelpText->IsStringQueued(TheText.Get("HM9_49")) ||
                    pHelpText->IsStringQueued(TheText.Get("HM9_49X")))
                    return 0;
            }
        }
    }
        CHud::SetHelpMessage(NULL, NULL, true, false, false, 0);
        return 0;
    case 999:
        CollectParameters(1);
        CHud::m_ItemToFlash = ScriptParams[0];
        return 0;
    }
    return -1;
}

int32 CTheScripts::GetUniqueScriptThingIndex(int32 ArrayIndex, UInt8 ArrayToUse)
{
    switch (ArrayToUse)
    {
    case 8:
        return (CPedGroups::ScriptReferenceIndex[ArrayIndex] << 16) | ArrayIndex;
    case 7:
        return (CDecisionMakerTypes::GetDecisionMakerTypes()->ScriptReferenceIndex[ArrayIndex] << 16) | ArrayIndex;
    }
    return -1;
}

int32 CTheScripts::GetNewUniqueScriptThingIndex(int32 ArrayIndex, UInt8 ArrayToUse)
{
    switch (ArrayToUse)
    {
    case 0:
        if (ScriptSphereArray[ArrayIndex].ReferenceIndex < 0xFFFE)
            ScriptSphereArray[ArrayIndex].ReferenceIndex++;
        else
            ScriptSphereArray[ArrayIndex].ReferenceIndex = 1;
        return (ScriptSphereArray[ArrayIndex].ReferenceIndex << 16) | ArrayIndex;
    case 1:
        if (ScriptEffectSystemArray[ArrayIndex].ReferenceIndex < 0xFFFE)
            ScriptEffectSystemArray[ArrayIndex].ReferenceIndex++;
        else
            ScriptEffectSystemArray[ArrayIndex].ReferenceIndex = 1;
        return (ScriptEffectSystemArray[ArrayIndex].ReferenceIndex << 16) | ArrayIndex;
    case 2:
        if (ScriptSearchLightArray[ArrayIndex].ReferenceIndex < 0xFFFE)
            ScriptSearchLightArray[ArrayIndex].ReferenceIndex++;
        else
            ScriptSearchLightArray[ArrayIndex].ReferenceIndex = 1;
        return (ScriptSearchLightArray[ArrayIndex].ReferenceIndex << 16) | ArrayIndex;
    case 3:
        if (ScriptCheckpointArray[ArrayIndex].ReferenceIndex < 0xFFFE)
            ScriptCheckpointArray[ArrayIndex].ReferenceIndex++;
        else
            ScriptCheckpointArray[ArrayIndex].ReferenceIndex = 1;
        return (ScriptCheckpointArray[ArrayIndex].ReferenceIndex << 16) | ArrayIndex;
    case 4:
        if (ScriptSequenceTaskArray[ArrayIndex].ReferenceIndex < 0xFFFE)
            ScriptSequenceTaskArray[ArrayIndex].ReferenceIndex++;
        else
            ScriptSequenceTaskArray[ArrayIndex].ReferenceIndex = 1;
        ScriptSequenceTaskArray[ArrayIndex].bUsed = TRUE;
        return (ScriptSequenceTaskArray[ArrayIndex].ReferenceIndex << 16) | ArrayIndex;
    case 5:
        if (gFireManager.m_Fires[ArrayIndex].ScriptReferenceIndex < 0xFFFE)
            gFireManager.m_Fires[ArrayIndex].ScriptReferenceIndex++;
        else
            gFireManager.m_Fires[ArrayIndex].ScriptReferenceIndex = 1;
        return (gFireManager.m_Fires[ArrayIndex].ScriptReferenceIndex << 16) | ArrayIndex;
    case 6:
        if (CScripted2dEffects::ScriptReferenceIndex[ArrayIndex] < 0xFFFE)
            CScripted2dEffects::ScriptReferenceIndex[ArrayIndex]++;
        else
            CScripted2dEffects::ScriptReferenceIndex[ArrayIndex] = 1;
        return (CScripted2dEffects::ScriptReferenceIndex[ArrayIndex] << 16) | ArrayIndex;
    case 7:
        if (CDecisionMakerTypes::GetDecisionMakerTypes()->ScriptReferenceIndex[ArrayIndex] < 0xFFFE)
            CDecisionMakerTypes::GetDecisionMakerTypes()->ScriptReferenceIndex[ArrayIndex]++;
        else
            CDecisionMakerTypes::GetDecisionMakerTypes()->ScriptReferenceIndex[ArrayIndex] = 1;
        return (CDecisionMakerTypes::GetDecisionMakerTypes()->ScriptReferenceIndex[ArrayIndex] << 16) | ArrayIndex;
    case 8:
        if (CPedGroups::ScriptReferenceIndex[ArrayIndex] < 0xFFFE)
            CPedGroups::ScriptReferenceIndex[ArrayIndex]++;
        else
            CPedGroups::ScriptReferenceIndex[ArrayIndex] = 1;
        return (CPedGroups::ScriptReferenceIndex[ArrayIndex] << 16) | ArrayIndex;
    }
    return -1;
}

int32 CTheScripts::GetActualScriptThingIndex(int32 Index, UInt8 ArrayToUse)
{
    UInt32 ReferenceIndexOfThisThing;
    Int32 ArrayIndex;

    if (Index == -1)
        return -1;

    ArrayIndex = Index & 0xFFFF;
    ReferenceIndexOfThisThing = (UInt32)Index >> 16;

    switch (ArrayToUse)
    {
    case 0:
        if (ScriptSphereArray[ArrayIndex].ReferenceIndex != ReferenceIndexOfThisThing)
            return -1;
        if (ScriptSphereArray[ArrayIndex].bUsed == FALSE)
            return -1;
        return ArrayIndex;
    case 1:
        if (ScriptEffectSystemArray[ArrayIndex].ReferenceIndex != ReferenceIndexOfThisThing)
            return -1;
        if (ScriptEffectSystemArray[ArrayIndex].bUsed == FALSE)
            return -1;
        return ArrayIndex;
    case 2:
        if (ScriptSearchLightArray[ArrayIndex].ReferenceIndex != ReferenceIndexOfThisThing)
            return -1;
        if (ScriptSearchLightArray[ArrayIndex].bUsed == FALSE)
            return -1;
        return ArrayIndex;
    case 3:
        if (ScriptCheckpointArray[ArrayIndex].ReferenceIndex != ReferenceIndexOfThisThing)
            return -1;
        if (ScriptCheckpointArray[ArrayIndex].bUsed == FALSE)
            return -1;
        return ArrayIndex;
    case 4:
        if (ScriptSequenceTaskArray[ArrayIndex].ReferenceIndex != ReferenceIndexOfThisThing)
            return -1;
        if (ScriptSequenceTaskArray[ArrayIndex].bUsed == FALSE)
            return -1;
        return ArrayIndex;
    case 5:
        if (gFireManager.m_Fires[ArrayIndex].ScriptReferenceIndex != ReferenceIndexOfThisThing)
            return -1;
        if (gFireManager.m_Fires[ArrayIndex].m_bCreatedByScript == FALSE)
            return -1;
        return ArrayIndex;
    case 6:
        if (CScripted2dEffects::ScriptReferenceIndex[ArrayIndex] != ReferenceIndexOfThisThing)
            return -1;
        if (CScripted2dEffects::ms_activated[ArrayIndex] == FALSE)
            return -1;
        return ArrayIndex;
    case 7:
        if (CDecisionMakerTypes::GetDecisionMakerTypes()->ScriptReferenceIndex[ArrayIndex] != ReferenceIndexOfThisThing)
            return -1;
        if (CDecisionMakerTypes::GetDecisionMakerTypes()->m_bIsActive[ArrayIndex] == FALSE)
            return -1;
        return ArrayIndex;
    case 8:
        if (CPedGroups::ScriptReferenceIndex[ArrayIndex] != ReferenceIndexOfThisThing)
            return -1;
        if (CPedGroups::ms_activeGroups[ArrayIndex] == FALSE)
            return -1;
        return ArrayIndex;
    }
    return -1;
}

void CTheScripts::DrawScriptSpheres()
{
    UInt32 loop;

    for (loop = 0; loop < 16; loop++)
    {
        if (ScriptSphereArray[loop].bUsed)
        {
            C3dMarkers::PlaceMarkerSet(ScriptSphereArray[loop].UniqueId, MARKER3D_CYLINDER2,
                                       ScriptSphereArray[loop].Centre, ScriptSphereArray[loop].Radius,
                                       COLMISSIONMARKER.red, COLMISSIONMARKER.green, COLMISSIONMARKER.blue, 228, 2048,
                                       0.1f, 0);
        }
    }
}

int32 CTheScripts::AddScriptSphere(UInt32 SphereId, CVector CentreCoords, float Radius)
{
    UInt32 loop = 0;

    while (ScriptSphereArray[loop].bUsed && loop < 16)
        loop++;
    ScriptSphereArray[loop].bUsed = TRUE;
    ScriptSphereArray[loop].UniqueId = SphereId + loop;
    ScriptSphereArray[loop].Centre = CentreCoords;
    ScriptSphereArray[loop].Radius = Radius;
    return GetNewUniqueScriptThingIndex(loop, 0);
}

void CTheScripts::RemoveScriptSphere(int32 ScriptSphereIndex)
{
    ScriptSphereIndex = GetActualScriptThingIndex(ScriptSphereIndex, 0);
    if (ScriptSphereIndex != -1)
    {
        ScriptSphereArray[ScriptSphereIndex].bUsed = FALSE;
        ScriptSphereArray[ScriptSphereIndex].UniqueId = 0;
    }
}

void CTheScripts::AddToBuildingSwapArray(CBuilding *pBildng, Int32 OldModIndx, Int32 NewModIndx)
{
    Bool8 Found;
    UInt16 loop;

    if (pBildng->GetIplIndex() != 0)
        return;

    Found = FALSE;
    loop = 0;
    while (loop < 25 && !Found)
    {
        if (BuildingSwapArray[loop].pBuilding == pBildng)
            Found = TRUE;
        else
            loop++;
    }

    if (Found)
    {
        if (BuildingSwapArray[loop].OldModelIndex == NewModIndx)
        {
            BuildingSwapArray[loop].pBuilding = NULL;
            BuildingSwapArray[loop].NewModelIndex = -1;
            BuildingSwapArray[loop].OldModelIndex = -1;
        }
        else
        {
            BuildingSwapArray[loop].NewModelIndex = NewModIndx;
        }
    }
    else
    {
        loop = 0;
        while (loop < 25 && !Found)
        {
            if (BuildingSwapArray[loop].pBuilding == NULL)
                Found = TRUE;
            else
                loop++;
        }

        if (Found)
        {
            BuildingSwapArray[loop].pBuilding = pBildng;
            BuildingSwapArray[loop].NewModelIndex = NewModIndx;
            BuildingSwapArray[loop].OldModelIndex = OldModIndx;
        }
    }
}

void CTheScripts::AddToInvisibilitySwapArray(CEntity *pEnt, bool bVisible)
{
    Bool8 Found;
    UInt16 loop;

    if (pEnt->GetIplIndex() != 0)
        return;

    Found = FALSE;
    loop = 0;
    while (loop < 20 && !Found)
    {
        if (InvisibilitySettingArray[loop].pEntity == pEnt)
            Found = TRUE;
        else
            loop++;
    }

    if (Found)
    {
        if (bVisible == true)
            InvisibilitySettingArray[loop].pEntity = NULL;
    }
    else
    {
        if (bVisible == false)
        {
            loop = 0;
            while (loop < 20 && !Found)
            {
                if (InvisibilitySettingArray[loop].pEntity == NULL)
                    Found = TRUE;
                else
                    loop++;
            }

            if (Found)
                InvisibilitySettingArray[loop].pEntity = pEnt;
        }
    }
}

void CTheScripts::UndoBuildingSwaps()
{
    UInt16 loop;

    for (loop = 0; loop < 25; loop++)
    {
        if (BuildingSwapArray[loop].pBuilding)
        {
            BuildingSwapArray[loop].pBuilding->ReplaceWithNewModel(BuildingSwapArray[loop].OldModelIndex);
            BuildingSwapArray[loop].pBuilding = NULL;
            BuildingSwapArray[loop].NewModelIndex = -1;
            BuildingSwapArray[loop].OldModelIndex = -1;
        }
    }
}

void CTheScripts::UndoEntityInvisibilitySettings()
{
    UInt16 loop;

    for (loop = 0; loop < 20; loop++)
    {
        if (InvisibilitySettingArray[loop].pEntity)
        {
            InvisibilitySettingArray[loop].pEntity->m_nFlags.bIsVisible = true;
            InvisibilitySettingArray[loop].pEntity->m_nFlags.bUsesCollision = true;
            InvisibilitySettingArray[loop].pEntity = NULL;
        }
    }
}
