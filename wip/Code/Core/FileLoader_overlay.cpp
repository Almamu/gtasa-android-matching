// Work in progress: 39 of the unit's 55 functions match. Left:
// - Not drafted: MatchAllModelStrings (4488 bytes), Load2dEffect (1840), LoadScene (1740), CObjectData::Initialise
//   (1384), CStreaming::Init2 (1268), LoadVehicleColours (1100), CStreaming::LoadCdDirectory(const char *, int32)
//   (900). LoadScene also inlines the static AddBuildingInstancesToWorld (line 3294), which has no copy of its own.
// - Waiting on other functions: LoadCarGenerator(const char *, int32) and LoadZone (LoadScene inlines them, so
//   their format strings go in .rodata), LoadVehicleUpgrades ("hydralics" and "stereo" are in .rodata, so another
//   function of the unit uses them, unconfirmed which), and LoadLevel and AddTexDictionaries (their only
//   difference is the pc-relative literal for MoveTexturesCB, which is right once the functions between them are
//   in place).
// - LoadObjectTypes and ReloadPaths: the original's size; the "end" test compares pLine[0] and pLine[1] in one
//   it-block and pLine[2] after it, where ours does pLine[0] alone and then the other two (ReloadPaths's
//   registers also differ). strncmp and the for loop changed nothing; the while loop is needed for the size.
// - LoadCollisionFile: 4 bytes over; the original reloads tempBuffer's address for each call and keeps the new
//   CColModel in r4.
// - CStreaming::LoadCdDirectory(): 156 bytes against 180; the original tests the first file's name before the
//   loop and again after the index test at the bottom.
#include "FileLoader.h"
#include "Debug.h"
#include "fileMgr.h"
#include "Game.h"
#include "../Buildings/IplStore.h"
#include "../Collision/ColStore.h"
#include "../FrontEnd/loadingscreen.h"
#include "../ModelInfo/AtomicModelInfo.h"
#include "../ModelInfo/ClumpModelInfo.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../ModelInfo/TimeModelInfo.h"
#include "../Peds/PedType.h"
#include "../Peds/population.h"
#include "../Audio/AEPedSpeechAudioEntity.h"
#include "../Animation/AnimManager.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../ModelInfo/WeaponModelInfo.h"
#include "../Collision/TempColModels.h"
#include "../Objects/ObjectData.h"
#include "../Renderer/Streaming.h"
#include "../Vehicles/train.h"
#include "../Control/garages.h"
#include "../Control/pickups.h"
#include "zones.h"
#include "../Pipes/CarFXRenderer.h"
#include "Camera.h"
#include "../RwStuff/MemoryMgr.h"
#include "../../RWMBR/SDK/src/baimras.h"
#include "KeyGen.h"
#include "../Collision/ColAccel.h"
#include "../Collision/ColModel.h"
#include "../Audio/audiozones.h"
#include "../Control/entryexits.h"
#include "../Renderer/occlusion.h"
#include "../Renderer/zonecull.h"
#include "../Control/stuntjump.h"
#include "TimeCycle.h"
#include "../Vehicles/handlingMgr.h"
#include "../RwStuff/TxdStore.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../../RWMBR/SDK/src/babintex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    char tag[4];
    int32 size;
} ColTag;

// defined in FileLoader.cpp
void GetNameAndDamage(const char *pName, char *pObjName, bool &bDamage);
// defined in NodeNamePlugin.cpp
const char *GetFrameNodeName(RwFrame *pFrame);
// defined in TxdLoad.cpp
RwTexDictionary *RwTexDictionaryGtaStreamRead(RwStream *pStream);
// defined in Loadingscreen.cpp
void LoadingScreen(const char *pMsg, const char *pMsg2, const char *pSplashName);

const char *GetFilename(const char *pPath)
{
    const char *pLastSlash = strrchr(pPath, '\\');
    return pLastSlash ? pLastSlash + 1 : pPath;
}

void LoadingScreenLoadingFile(const char *pFilename)
{
    sprintf(gString, "Loading %s", GetFilename(pFilename));
    LoadingScreen("Loading the Game", gString, NULL);
}

void PrintGapsInModelInfoArray()
{
    int32 i;
    int32 start;
}

void MatchAllModelStrings();

void CFileLoader::LoadLevel(const char *pDatFilename)
{
    u_native fd;
    char *pLine;
    char filename[64];
    char *pFilename;
    RwTexDictionary *pCurrentTxd = RwTexDictionaryGetCurrent();
    RwTexDictionary *pTxd;
    bool startedLoadingIPLs = false;
    eLevelName oldLevel;
    char *pSplash;

    if (pCurrentTxd == NULL)
    {
        pCurrentTxd = RwTexDictionaryCreate();
        RwTexDictionarySetCurrent(pCurrentTxd);
    }

    fd = CFileMgr::OpenFile(pDatFilename, "r");

    while ((pLine = LoadLine(fd)) != NULL)
    {
        if (*pLine == '#')
            continue;

        if (!strncmp("EXIT", pLine, 4))
            break;

        if (!strncmp("TEXDICTION", pLine, 10))
        {
            strcpy(filename, pLine + 11);
            LoadingScreenLoadingFile(filename);
            pTxd = LoadTexDictionary(filename);
            AddTexDictionaries(pCurrentTxd, pTxd);
            RwTexDictionaryDestroy(pTxd);
        }
        else if (!strncmp("IMG", pLine, 3))
        {
            pFilename = pLine + 4;
            if (strcmp(pFilename, "MODELS\\GTA_INT.IMG"))
            {
                if (!strncmp(pFilename, "MODELS", 6))
                {
                    pFilename++;
                    strncpy(pFilename, "TEXDB", 5);
                }
                if (!strcmp(pFilename, "DATA\\SCRIPT\\SCRIPT.IMG"))
                    CStreaming::AddImageToList("DATA\\SCRIPT\\SCRIPTV1.IMG", true);
                else
                    CStreaming::AddImageToList(pFilename, true);
            }
        }
        else if (!strncmp("COLFILE", pLine, 7))
        {
            pFilename = pLine + 10;
            LoadingScreenLoadingFile(pFilename);
            LoadCollisionFile(pFilename, LEVEL_GENERIC);
        }
        else if (!strncmp("MODELFILE", pLine, 9))
        {
            pFilename = pLine + 10;
            LoadingScreenLoadingFile(pFilename);
            LoadAtomicFile(pFilename);
        }
        else if (!strncmp("HIERFILE", pLine, 8))
        {
            pFilename = pLine + 9;
            LoadingScreenLoadingFile(pFilename);
            LoadClumpFile(pFilename);
        }
        else if (!strncmp("IDE", pLine, 3))
        {
            pFilename = pLine + 4;
            LoadingScreenLoadingFile(pFilename);
            LoadObjectTypes(pFilename);
        }
        else if (!strncmp("IPL", pLine, 3))
        {
            if (!startedLoadingIPLs)
                MatchAllModelStrings();

            strcpy(filename, pLine + 4);

            if (!startedLoadingIPLs)
            {
                LoadingScreenLoadingFile("Object Data");
                CObjectData::Initialise("DATA\\OBJECT.DAT", false);
                LoadingScreenLoadingFile("Setup vehicle info data");
                CVehicleModelInfo::SetupCommonData();
                LoadingScreenLoadingFile("Streaming Init");
                CStreaming::Init();
                CLoadingScreen::NewChunkLoaded();
                LoadingScreenLoadingFile("Collision");
                CColStore::LoadAllBoundingBoxes();

                for (int32 i = 0; i < 20000; i++)
                {
                    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(i);
                    if (pModelInfo)
                        pModelInfo->ConvertAnimFileIndex();
                }
            }

            LoadingScreenLoadingFile(filename);
            LoadScene(filename);
            startedLoadingIPLs = true;
        }
    }

    CFileMgr::CloseFile(fd);

    RwTexDictionarySetCurrent(pCurrentTxd);

    if (startedLoadingIPLs)
    {
        CIplStore::LoadAllRemainingIpls();
        CColStore::BoundingBoxesPostProcess();
        CTrain::InitTrains();
        CColStore::RemoveAllCollision();
    }
}

RwTexDictionary *CFileLoader::LoadTexDictionary(const char *pFilename)
{
    RwTexDictionary *pTxd = NULL;
    RwStream *pStream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, pFilename);

    if (pStream)
    {
        if (RwStreamFindChunk(pStream, rwID_TEXDICTIONARY, NULL, NULL))
            pTxd = RwTexDictionaryGtaStreamRead(pStream);
        RwStreamClose(pStream, NULL);
    }

    if (pTxd == NULL)
        pTxd = RwTexDictionaryCreate();
    return pTxd;
}

void CFileLoader::SaveTexDictionary(RwTexDictionary *pTxd, const char *pFilename)
{
    RwStream *pStream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMWRITE, pFilename);

    if (pStream)
    {
        RwTexDictionaryStreamWrite(pTxd, pStream);
        RwStreamClose(pStream, NULL);
    }
}

static RwTexture *MoveTexturesCB(RwTexture *pTexture, void *pData)
{
    RwTexDictionary *pTxd = (RwTexDictionary *)pData;
    RwTexDictionaryAddTexture(pTxd, pTexture);
    return pTexture;
}

void CFileLoader::AddTexDictionaries(RwTexDictionary *pMasterTxd, RwTexDictionary *pTxd)
{
    RwTexDictionaryForAllTextures(pTxd, MoveTexturesCB, pMasterTxd);
}

RpAtomic *CFileLoader::FindRelatedModelInfoCB(RpAtomic *pAtomic, void *data)
{
    RpClump *pClump = (RpClump *)data;
    RwFrame *pFrame;
    RwFrame *pNewFrame;
    char objName[21];
    int32 index;
    CBaseModelInfo *pModel;
    bool bDamage;

    GetNameAndDamage(GetFrameNodeName(RpAtomicGetFrame(pAtomic)), objName, bDamage);
    pModel = CModelInfo::GetModelInfo(objName, &index);
    if (pModel)
    {
        CAtomicModelInfo *pAtomicModel = pModel->AsAtomicModelInfoPtr();
        CVisibilityPlugins::SetAtomicRenderCallback(pAtomic, NULL);
        if (bDamage)
        {
            CDamageAtomicModelInfo *pDamageModel = pAtomicModel->AsDamageAtomicModelInfoPtr();
            pDamageModel->SetDamagedAtomic(pAtomic);
        }
        else
            pAtomicModel->SetAtomic(pAtomic);

        RpClumpRemoveAtomic(pClump, pAtomic);
        pNewFrame = RwFrameCreate();
        RpAtomicSetFrame(pAtomic, pNewFrame);
        CVisibilityPlugins::SetModelInfoIndex(pAtomic, index);
    }
    return pAtomic;
}

void CFileLoader::LoadAtomicFile(const char *pFilename)
{
    RwStream *pStream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, pFilename);
    RpClump *pClump;

    if (RwStreamFindChunk(pStream, rwID_CLUMP, NULL, NULL))
    {
        pClump = RpClumpStreamRead(pStream);
        if (pClump)
        {
            RpClumpForAllAtomics(pClump, FindRelatedModelInfoCB, pClump);
            RpClumpDestroy(pClump);
        }
    }
    RwStreamClose(pStream, NULL);
}

void CFileLoader::LoadClumpFile(const char *pFilename)
{
    RwStream *pStream;
    RpClump *pClump;

    pStream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, pFilename);
    while (RwStreamFindChunk(pStream, rwID_CLUMP, NULL, NULL))
    {
        pClump = RpClumpStreamRead(pStream);
        if (pClump)
        {
            RwFrame *pFrame = RpClumpGetFrame(pClump);
            CClumpModelInfo *pModel = (CClumpModelInfo *)CModelInfo::GetModelInfo(GetFrameNodeName(pFrame), NULL);
            if (pModel)
                pModel->SetClump(pClump);
            else
                RpClumpDestroy(pClump);
        }
    }
    RwStreamClose(pStream, NULL);
}

void CFileLoader::LoadObjectTypes(const char *pFilename)
{
    enum IDELoadingStatus
    {
        LOADING_NOTHING,
        LOADING_OBJECTS,
        LOADING_MLO,
        LOADING_TIMEOBJS,
        LOADING_WEAPONS,
        LOADING_CLUMP,
        LOADING_ANIMATED_CLUMP,
        LOADING_VEHICLES,
        LOADING_PEDS,
        LOADING_PATHS,
        LOADING_2DEFFECTS,
        LOADING_TXDPARENTS,
    };

    char *pLine;
    int32 lineNum;
    IDELoadingStatus status = LOADING_NOTHING;
    int32 currentMlo;
    int32 pathId, pathNode = -1;
    int32 pathType;
    int32 maxIndex;
    int32 minIndex;
    int32 index;

    u_native id = CFileMgr::OpenFile(pFilename, "rb");

    char strFilename[255];
    strcpy(strFilename, pFilename);

    while ((pLine = LoadLine(id)) != NULL)
    {
        if (*pLine == '\0' || *pLine == '#')
            continue;

        if (status == LOADING_NOTHING)
        {
            if (pLine[0] == 'o' && pLine[1] == 'b' && pLine[2] == 'j' && pLine[3] == 's')
                status = LOADING_OBJECTS;
            else if (pLine[0] == 't' && pLine[1] == 'o' && pLine[2] == 'b' && pLine[3] == 'j')
                status = LOADING_TIMEOBJS;
            else if (pLine[0] == 'w' && pLine[1] == 'e' && pLine[2] == 'a' && pLine[3] == 'p')
                status = LOADING_WEAPONS;
            else if (pLine[0] == 'h' && pLine[1] == 'i' && pLine[2] == 'e' && pLine[3] == 'r')
                status = LOADING_CLUMP;
            else if (pLine[0] == 'a' && pLine[1] == 'n' && pLine[2] == 'i' && pLine[3] == 'm')
                status = LOADING_ANIMATED_CLUMP;
            else if (pLine[0] == 'c' && pLine[1] == 'a' && pLine[2] == 'r' && pLine[3] == 's')
                status = LOADING_VEHICLES;
            else if (pLine[0] == 'p' && pLine[1] == 'e' && pLine[2] == 'd' && pLine[3] == 's')
                status = LOADING_PEDS;
            else if (pLine[0] == 'p' && pLine[1] == 'a' && pLine[2] == 't' && pLine[3] == 'h')
                status = LOADING_PATHS;
            else if (pLine[0] == '2' && pLine[1] == 'd' && pLine[2] == 'f' && pLine[3] == 'x')
                status = LOADING_2DEFFECTS;
            else if (pLine[0] == 't' && pLine[1] == 'x' && pLine[2] == 'd' && pLine[3] == 'p')
                status = LOADING_TXDPARENTS;
        }
        else if (pLine[0] == 'e' && pLine[1] == 'n' && pLine[2] == 'd')
        {
            status = LOADING_NOTHING;
        }
        else
        {
            switch (status)
            {
            case LOADING_OBJECTS:
                LoadObject(pLine);
                break;
            case LOADING_TIMEOBJS:
                LoadTimeObject(pLine);
                break;
            case LOADING_WEAPONS:
                LoadWeaponObject(pLine);
                break;
            case LOADING_CLUMP:
                LoadClumpObject(pLine);
                break;
            case LOADING_ANIMATED_CLUMP:
                LoadAnimatedClumpObject(pLine);
                break;
            case LOADING_VEHICLES:
                LoadVehicleObject(pLine);
                break;
            case LOADING_PEDS:
                LoadPedObject(pLine);
                break;
            case LOADING_PATHS:
                if (pathNode == -1)
                {
                    pathId = LoadPathHeader(pLine, pathType);
                    pathNode = 0;
                }
                else
                {
                    if (pathType == 0)
                        LoadPedPathNode(pLine, pathId, pathNode);
                    else if (pathType == 1)
                        LoadCarPathNode(pLine, pathId, pathNode, false);
                    else if (pathType == 2)
                        LoadCarPathNode(pLine, pathId, pathNode, true);
                    pathNode++;
                    if (pathNode == 12)
                        pathNode = -1;
                }
                break;
            case LOADING_2DEFFECTS:
                Load2dEffect(pLine);
                break;
            case LOADING_TXDPARENTS:
                LoadTXDParent(pLine);
                break;
            }
        }
    }

    CFileMgr::CloseFile(id);
}

void CFileLoader::ReloadObjectTypes(const char *pFilename)
{
}

void CFileLoader::ReloadPaths(const char *pFilename)
{
    enum IDELoadingStatus
    {
        LOADING_NOTHING,
        LOADING_PATHS,
    };

    char *pLine;
    int32 lineNum;
    IDELoadingStatus status = LOADING_NOTHING;
    int32 currentMlo;
    int32 pathId, pathNode = -1;
    int32 pathType;

    u_native id = CFileMgr::OpenFile(pFilename, "r");

    while ((pLine = LoadLine(id)) != NULL)
    {
        if (*pLine == '\0' || *pLine == '#')
            continue;

        if (status == LOADING_NOTHING)
        {
            if (pLine[0] == 'p' && pLine[1] == 'a' && pLine[2] == 't' && pLine[3] == 'h')
            {
                status = LOADING_PATHS;
                ThePaths.AllocatePathFindInfoMem();
            }
        }
        else if (pLine[0] == 'e' && pLine[1] == 'n' && pLine[2] == 'd')
        {
            status = LOADING_NOTHING;
        }
        else if (status == LOADING_PATHS)
        {
            if (pathNode == -1)
            {
                pathId = LoadPathHeader(pLine, pathType);
                pathNode = 0;
            }
            else
            {
                if (pathType == 0)
                    LoadPedPathNode(pLine, pathId, pathNode);
                else if (pathType == 1)
                    LoadCarPathNode(pLine, pathId, pathNode, false);
                else if (pathType == 2)
                    LoadCarPathNode(pLine, pathId, pathNode, true);
                pathNode++;
                if (pathNode == 12)
                    pathNode = -1;
            }
        }
    }

    CFileMgr::CloseFile(id);
}

void SetBaseModelInfoFlags(CBaseModelInfo *pModelInfo, uint32 flags)
{
    pModelInfo->SetDrawLast(flags & 0xc);
    pModelInfo->SetDrawAdditive(flags & 8);
    pModelInfo->SetDontWriteZBuffer(flags & 0x40);
    pModelInfo->SetDontCastShadowsOn(flags & 0x80);
    pModelInfo->SetIsBackFaceCulled(!(flags & 0x200000));
}

void SetAtomicModelInfoFlags(CAtomicModelInfo *pModelInfo, uint32 flags)
{
    SetBaseModelInfoFlags(pModelInfo, flags);
    pModelInfo->SetWetRoadReflection(flags & 1);
    pModelInfo->SetIsCodeGlass(flags & 0x200);
    pModelInfo->SetIsArtistGlass(flags & 0x400);
    pModelInfo->SetIsGarageDoor(flags & 0x800);
    pModelInfo->SetIsTree(flags & 0x2000);
    pModelInfo->SetIsPalmTree(flags & 0x4000);
    pModelInfo->SetDontCollideWithFlyer(flags & 0x8000);
    pModelInfo->SetIsTag(flags & 0x100000);
    pModelInfo->SetDoesNotProvideCover(flags & 0x400000);
    pModelInfo->SetIsDisplayInWetOnly(flags & 0x80000);
}

void SetClumpModelInfoFlags(CClumpModelInfo *pModelInfo, uint32 flags)
{
    SetBaseModelInfoFlags(pModelInfo, flags);
    pModelInfo->SetIsDoor(flags & 0x20);
}

int32 CFileLoader::LoadObject(const char *pLine)
{
    int32 modelIndex;
    char name[21];
    char txdName[21];
    float lodDist;
    uint32 flags;

    if (sscanf(pLine, "%d %s %s %f %d", &modelIndex, name, txdName, &lodDist, &flags) != 5 || lodDist < 4.0f)
    {
        int32 numberLod;
        float lodDists[2];

        if (sscanf(pLine, "%d %s %s %d", &modelIndex, name, txdName, &numberLod) != 4)
            return -1;

        switch (numberLod)
        {
        case 1:
            sscanf(pLine, "%d %s %s %d %f %d", &modelIndex, name, txdName, &numberLod, &lodDist, &flags);
            break;
        case 2:
            sscanf(pLine, "%d %s %s %d %f %f %d", &modelIndex, name, txdName, &numberLod, &lodDist, &lodDists[0],
                   &flags);
            break;
        case 3:
            sscanf(pLine, "%d %s %s %d %f %f %f %d", &modelIndex, name, txdName, &numberLod, &lodDist, &lodDists[0],
                   &lodDists[1], &flags);
            break;
        }
    }

    CAtomicModelInfo *pModelInfo;
    if (flags & 0x1000)
        pModelInfo = CModelInfo::AddDamageAtomicModel(modelIndex);
    else
        pModelInfo = CModelInfo::AddAtomicModel(modelIndex);

    pModelInfo->SetLodDistance(lodDist);
    pModelInfo->SetModelName(name);
    pModelInfo->SetTexDictionary(txdName, CStreaming::GetModelCDName(modelIndex));
    SetAtomicModelInfoFlags(pModelInfo, flags);

    return modelIndex;
}

int32 CFileLoader::LoadTimeObject(const char *pLine)
{
    int32 modelIndex;
    char name[21];
    char txdName[21];
    float lodDist;
    uint32 flags;
    int32 timeOn, timeOff;

    if (sscanf(pLine, "%d %s %s %f %d %d %d", &modelIndex, name, txdName, &lodDist, &flags, &timeOn, &timeOff) != 7 ||
        lodDist < 4.0f)
    {
        int32 numberLod;
        float lodDists[2];

        if (sscanf(pLine, "%d %s %s %d", &modelIndex, name, txdName, &numberLod) != 4)
            return -1;

        switch (numberLod)
        {
        case 1:
            sscanf(pLine, "%d %s %s %d %f %d %d %d", &modelIndex, name, txdName, &numberLod, &lodDist, &flags, &timeOn,
                   &timeOff);
            break;
        case 2:
            sscanf(pLine, "%d %s %s %d %f %f %d %d %d", &modelIndex, name, txdName, &numberLod, &lodDist, &lodDists[0],
                   &flags, &timeOn, &timeOff);
            break;
        case 3:
            sscanf(pLine, "%d %s %s %d %f %f %f %d %d %d", &modelIndex, name, txdName, &numberLod, &lodDist,
                   &lodDists[0], &lodDists[1], &flags, &timeOn, &timeOff);
            break;
        }
    }

    CAtomicModelInfo *pModelInfo = CModelInfo::AddTimeModel(modelIndex);
    CTimeInfo *pTimeInfo = pModelInfo->GetTimeInfo();

    pModelInfo->SetLodDistance(lodDist);
    pModelInfo->SetModelName(name);
    pModelInfo->SetTexDictionary(txdName, CStreaming::GetModelCDName(modelIndex));

    pTimeInfo->SetTimes(timeOn, timeOff);

    SetAtomicModelInfoFlags(pModelInfo, flags);

    CTimeInfo *pOtherTimeInfo = pTimeInfo->FindOtherTimeModel(name);
    if (pOtherTimeInfo)
        pOtherTimeInfo->SetOtherTimeModel(modelIndex);

    return modelIndex;
}

int32 CFileLoader::LoadWeaponObject(const char *pLine)
{
    volatile int32 index;
    char name[21];
    char txdName[21];
    char animFileName[16];
    int32 numLods;
    float lodDist;

    sscanf(pLine, "%d %s %s %s %d %f", (int32 *)&index, name, txdName, animFileName, &numLods, &lodDist);

    CWeaponModelInfo *pModelInfo = CModelInfo::AddWeaponModel(index);
    pModelInfo->SetModelName(name);
    pModelInfo->SetLodDistance(lodDist);
    pModelInfo->SetTexDictionary(txdName, CStreaming::GetModelCDName(index));
    pModelInfo->SetAnimFile(animFileName);
    pModelInfo->SetColModel(&CTempColModels::ms_colModelWeapon, false);

    return index;
}

int32 CFileLoader::LoadClumpObject(const char *pLine)
{
    int32 id = -1;
    char name[24];
    char txdname[24];
    char animFileName[16];
    CClumpModelInfo *pModel;
    float lodDistance;

    if (sscanf(pLine, "%d %s %s", &id, name, txdname) == 3)
    {
        pModel = CModelInfo::AddClumpModel(id);
        pModel->SetModelName(name);
        pModel->SetTexDictionary(txdname, CStreaming::GetModelCDName(id));
        pModel->SetColModel(&CTempColModels::ms_colModelBBox, false);
        return id;
    }

    return -1;
}

int32 CFileLoader::LoadAnimatedClumpObject(const char *pLine)
{
    int32 id = -1;
    char name[24];
    char txdname[24];
    char animFileName[16] = "null";
    CClumpModelInfo *pModel;
    float lodDistance = 2000.0f;
    int flags;

    if (sscanf(pLine, "%d %s %s %s %f %d", &id, name, txdname, animFileName, &lodDistance, &flags) == 6)
    {
        pModel = CModelInfo::AddClumpModel(id);
        pModel->SetModelName(name);
        pModel->SetTexDictionary(txdname, CStreaming::GetModelCDName(id));
        pModel->SetLodDistance(lodDistance);
        pModel->SetAnimFile(animFileName);

        SetClumpModelInfoFlags(pModel, flags);

        if (strcmp(animFileName, "null"))
            pModel->SetIsAnimated(true);
        return id;
    }

    return -1;
}

int32 CFileLoader::LoadVehicleObject(const char *pLine)
{
    int32 vehicleId = -1;
    char name[24];
    char txdName[24];
    char typeString[8];
    char handlingString[16];
    char animFileName[16];
    char gameName[32];
    CVehicleModelInfo *pModel;
    int32 wheelId = 0;
    float wheelScale = 1.0f, wheelScaleRear = 1.0f;
    int32 wheelClass = -1;
    int32 handlingId;
    char rating[16];
    int32 freq;
    char *pChar;
    int32 flags;
    uint32 rules;
    int32 vehicleTxdSlot = CTxdStore::FindTxdSlot("vehicle");

    if (vehicleTxdSlot == -1)
        vehicleTxdSlot = CTxdStore::AddTxdSlot("vehicle", "txd", true);

    sscanf(pLine, "%d %s %s %s %s %s %s %s %d %d %x %d %f %f %d", &vehicleId, name, txdName, typeString, handlingString,
           gameName, animFileName, rating, &freq, &flags, &rules, &wheelId, &wheelScale, &wheelScaleRear, &wheelClass);

    pModel = CModelInfo::AddVehicleModel(vehicleId);
    pModel->SetModelName(name);
    pModel->SetTexDictionary(txdName, CStreaming::GetModelCDName(vehicleId));
    CTxdStore::SetParentTxdSlot(pModel->GetTexDictionary(), vehicleTxdSlot);
    pModel->SetAnimFile(animFileName);

    pChar = gameName;
    while (*pChar++)
    {
        if (*pChar == '_')
            *pChar = ' ';
    }
    pModel->SetGameName(gameName);
    pModel->SetFlags(flags);
    pModel->SetComponentRulesMask(rules);

    if (!strcmp(typeString, "car"))
    {
        pModel->SetWheels(wheelId, wheelScale, wheelScaleRear);
        pModel->SetVehicleClass(VEHICLE_TYPE_CAR);
    }
    else if (!strcmp(typeString, "mtruck"))
    {
        pModel->SetWheels(wheelId, wheelScale, wheelScaleRear);
        pModel->SetVehicleClass(VEHICLE_TYPE_MONSTERTRUCK);
    }
    else if (!strcmp(typeString, "quad"))
    {
        pModel->SetWheels(wheelId, wheelScale, wheelScaleRear);
        pModel->SetVehicleClass(VEHICLE_TYPE_QUADBIKE);
    }
    else if (!strcmp(typeString, "heli"))
    {
        pModel->SetWheels(wheelId, wheelScale, wheelScaleRear);
        pModel->SetVehicleClass(VEHICLE_TYPE_HELI);
    }
    else if (!strcmp(typeString, "plane"))
    {
        pModel->SetWheels(wheelId, wheelScale, wheelScaleRear);
        pModel->SetVehicleClass(VEHICLE_TYPE_PLANE);
    }
    else if (!strcmp(typeString, "boat"))
    {
        pModel->SetVehicleClass(VEHICLE_TYPE_BOAT);
    }
    else if (!strcmp(typeString, "train"))
    {
        pModel->SetVehicleClass(VEHICLE_TYPE_TRAIN);
    }
    else if (!strcmp(typeString, "f_heli"))
    {
        pModel->SetVehicleClass(VEHICLE_TYPE_HELI);
    }
    else if (!strcmp(typeString, "f_plane"))
    {
        pModel->SetWheels(wheelId, 1.0f, 1.0f);
        pModel->SetVehicleClass(VEHICLE_TYPE_FAKE_PLANE);
    }
    else if (!strcmp(typeString, "bike"))
    {
        pModel->SetBikeVars(wheelId, wheelScale, wheelScaleRear);
        pModel->SetVehicleClass(VEHICLE_TYPE_BIKE);
    }
    else if (!strcmp(typeString, "bmx"))
    {
        pModel->SetBikeVars(wheelId, wheelScale, wheelScaleRear);
        pModel->SetVehicleClass(VEHICLE_TYPE_BMX);
    }
    else if (!strcmp(typeString, "trailer"))
    {
        pModel->SetWheels(wheelId, wheelScale, wheelScaleRear);
        pModel->SetVehicleClass(VEHICLE_TYPE_TRAILER);
    }

    pModel->SetHandlingId(mod_HandlingManager.GetHandlingId(handlingString));
    pModel->SetWheelUpgradeClass(wheelClass);

    if (!strcmp(rating, "normal"))
        pModel->SetVehicleList(0);
    else if (!strcmp(rating, "poorfamily"))
        pModel->SetVehicleList(1);
    else if (!strcmp(rating, "richfamily"))
        pModel->SetVehicleList(2);
    else if (!strcmp(rating, "executive"))
        pModel->SetVehicleList(3);
    else if (!strcmp(rating, "worker"))
        pModel->SetVehicleList(4);
    else if (!strcmp(rating, "big"))
        pModel->SetVehicleList(5);
    else if (!strcmp(rating, "taxi"))
        pModel->SetVehicleList(6);
    else if (!strcmp(rating, "moped"))
        pModel->SetVehicleList(7);
    else if (!strcmp(rating, "motorbike"))
        pModel->SetVehicleList(8);
    else if (!strcmp(rating, "leisureboat"))
        pModel->SetVehicleList(9);
    else if (!strcmp(rating, "workerboat"))
        pModel->SetVehicleList(10);
    else if (!strcmp(rating, "bicycle"))
        pModel->SetVehicleList(11);
    else if (!strcmp(rating, "ignore"))
    {
        pModel->SetVehicleList(-1);
        return vehicleId;
    }

    pModel->SetVehicleFreq(freq);

    return vehicleId;
}

int32 CFileLoader::LoadPedObject(const char *pLine)
{
    int32 id = -1;
    char name[24];
    char txdname[24];
    char animtype[24];
    char animFileName[16];
    char pedtype[24];
    char pedstats[24];
    CPedModelInfo *pModel;
    AssocGroupId animGrp = (AssocGroupId)CAnimManager::GetNumAnimAssocDefinitions();
    uint32 bDrivesCars, Flags;
    int32 radio1, radio2;
    char audioPedType[20];
    Int16 audioPedTypeNum;
    char firstVoice[60];
    char lastVoice[60];

    sscanf(pLine, "%d %s %s %s %s %s %x %x %s %d %d %s %s %s", &id, name, txdname, pedtype, pedstats, animtype,
           &bDrivesCars, &Flags, animFileName, &radio1, &radio2, audioPedType, firstVoice, lastVoice);

    pModel = CModelInfo::AddPedModel(id);
    pModel->SetModelName(name);
    pModel->SetTexDictionary(txdname, CStreaming::GetModelCDName(id));
    pModel->SetAnimFile(animFileName);
    pModel->SetColModel(&CTempColModels::ms_colModelPed1, false);

    pModel->SetDefaultPedType(CPedType::FindPedType(pedtype));
    pModel->SetDefaultPedStats(CPedStats::GetPedStatType(pedstats));

    for (int32 i = 0; i < CAnimManager::GetNumAnimAssocDefinitions(); i++)
    {
        if (!strcmp(animtype, CAnimManager::GetAnimGroupName((AssocGroupId)i)))
        {
            animGrp = (AssocGroupId)i;
            break;
        }
    }

    pModel->SetMotionAnimGroup(animGrp);
    pModel->SetCanDriveCars(bDrivesCars);
    pModel->SetFlags(Flags);
    pModel->SetRadioStations(radio1 + 1, radio2 + 1);
    pModel->SetRace(CPopulation::FindPedRaceFromName(name));

    audioPedTypeNum = CAEPedSpeechAudioEntity::GetAudioPedType(audioPedType);
    pModel->SetAudioPedType(audioPedTypeNum);
    pModel->SetFirstVoice(CAEPedSpeechAudioEntity::GetVoice(firstVoice, audioPedTypeNum));
    pModel->SetLastVoice(CAEPedSpeechAudioEntity::GetVoice(lastVoice, audioPedTypeNum));
    pModel->SetNextVoice(pModel->GetFirstVoice());

    return id;
}

int32 CFileLoader::LoadPathHeader(const char *pLine, int32 &type)
{
    char *PathName[21];
    int32 nPathIndex;

    sscanf(pLine, "%d %d %s", &type, &nPathIndex, PathName);
    return nPathIndex;
}

void CFileLoader::LoadPedPathNode(const char *pLine, int32 pathId, int32 nodeId)
{
    int32 type, linkedTo, linkType, lanesIn, lanesOut, speed, flags, special;
    float x, y, z, width, density;
    int32 numArgs;

    density = 1.0f;
    special = 0;

    numArgs = sscanf(pLine, "%d %d %d %f %f %f %f %d %d %d %d %f %d", &type, &linkedTo, &linkType, &x, &y, &z, &width,
                     &lanesIn, &lanesOut, &speed, &flags, &density, &special);

    if (pathId == -1)
        ThePaths.StoreDetachedNodeInfoPed(nodeId, type, linkedTo, (int32)x, (int32)y, (int32)z, width, linkType,
                                          flags & 1, flags & 4, density * 15.0f, flags & 0x800, special, false);
    else
        ThePaths.StoreNodeInfoPed(pathId, nodeId, type, linkedTo, x, y, z, width, linkType, density * 15.0f, special,
                                  0);
}

void CFileLoader::LoadCarPathNode(const char *pLine, int32 pathId, int32 nodeId, bool bOnWater)
{
    int32 type, linkedTo, linkType, lanesIn, lanesOut, speed, flags, special;
    float x, y, z, islandWidth, density;
    int32 numArgs;

    density = 1.0f;
    special = 0;

    numArgs = sscanf(pLine, "%d %d %d %f %f %f %f %d %d %d %d %f %d", &type, &linkedTo, &linkType, &x, &y, &z,
                     &islandWidth, &lanesIn, &lanesOut, &speed, &flags, &density, &special);

    if (pathId == -1)
        ThePaths.StoreDetachedNodeInfoCar(nodeId, type, linkedTo, (int32)x, (int32)y, (int32)z, islandWidth, lanesIn,
                                          lanesOut, flags & 1, flags & 4, speed, flags & 2, bOnWater, density * 15.0f,
                                          false, special);
    else
        ThePaths.StoreNodeInfoCar(pathId, nodeId, type, linkedTo, x, y, z, islandWidth, lanesIn, lanesOut, flags & 1,
                                  flags & 4, speed, flags & 2, bOnWater, density * 15.0f, special);
}

void CFileLoader::LoadTXDParent(const char *pLine)
{
    char txdName[32];
    char txdParentName[32];

    sscanf(pLine, "%s %s", txdName, txdParentName);

    int32 txdSlot = CTxdStore::FindTxdSlot(txdName);
    if (txdSlot == -1)
        txdSlot = CTxdStore::AddTxdSlot(txdName, "cutscene", false);

    int32 txdParentSlot = CTxdStore::FindTxdSlot(txdParentName);
    if (txdParentSlot == -1)
        txdParentSlot = CTxdStore::AddTxdSlot(txdParentName, "gta3", false);

    CTxdStore::SetParentTxdSlot(txdSlot, txdParentSlot);
}

void CFileLoader::LoadEntryExit(const char *pLine)
{
    float px, py, pz, prot;
    float wx, wy, wz;
    float spawnx, spawny, spawnz, spawnrot;
    int32 areacode, flags, extracol;
    char cTemp[32];
    char *p_cIndex;
    float posX, posY, posZ;
    float normX, normY, normZ;
    int32 numRandomPeds = 2;
    int32 openTime = 0;
    int32 shutTime = 24;

    int32 iNumVals = sscanf(pLine, "%f %f %f %f %f %f %f %f %f %f %f %d %d %s %d %d %d %d", &px, &py, &pz, &prot, &wx,
                            &wy, &wz, &spawnx, &spawny, &spawnz, &spawnrot, &areacode, &flags, cTemp, &extracol,
                            &numRandomPeds, &openTime, &shutTime);

    p_cIndex = strrchr(cTemp, '"');
    if (p_cIndex)
    {
        *p_cIndex = '\0';
        p_cIndex = &cTemp[1];
    }

    int32 index = CEntryExitManager::AddOne(px, py, pz, prot, wx, wy, wz, spawnx, spawny, spawnz, spawnrot, areacode,
                                            flags, extracol, openTime, shutTime, numRandomPeds, p_cIndex);

    CEntryExit *pEE = CEntryExitManager::GetEntryExit(index);

    if (flags & 0x1)
        pEE->SetFlag(0x1);
    if (flags & 0x2)
        pEE->SetFlag(0x2);
    if (flags & 0x4)
        pEE->SetFlag(0x4);
    if (flags & 0x8)
        pEE->SetFlag(0x8);
    if (flags & 0x10)
        pEE->SetFlag(0x10);
    if (flags & 0x20)
        pEE->SetFlag(0x20);
    if (flags & 0x40)
        pEE->SetFlag(0x40);
    if (flags & 0x80)
        pEE->SetFlag(0x80);
}

void CFileLoader::LoadGarage(const char *pLine)
{
    float x1, y1, z1;
    float x2, y2;
    float x3, y3;
    float ztop;
    int32 flag;
    int32 type;
    char cBuffer[8];

    if (sscanf(pLine, "%f %f %f %f %f %f %f %f %d %d %s", &x1, &y1, &z1, &x2, &y2, &x3, &y3, &ztop, &flag, &type,
               cBuffer) == 11)
        CGarages::AddOne(x1, y1, z1, x2, y2, x3, y3, ztop, type, 0, cBuffer, flag);
}

void CFileLoader::LoadTimeCyclesModifier(const char *pLine)
{
    CBox bBox;
    Int32 farClip;
    Int32 index;
    float fPercentage;
    float fRange = 100.0f, fDirLightMult = 1.0f, fLODMult = 1.0f;
    float fMinX, fMinY, fMinZ, fMaxX, fMaxY, fMaxZ;

    Int32 NumArgs = sscanf(pLine, "%f %f %f %f %f %f %d %d %f %f %f %f", &fMinX, &fMinY, &fMinZ, &fMaxX, &fMaxY, &fMaxZ,
                           &farClip, &index, &fPercentage, &fRange, &fDirLightMult, &fLODMult);

    if (NumArgs < 12)
        fLODMult = fDirLightMult;

    bBox.Set(CVector(fMinX, fMinY, fMinZ), CVector(fMaxX, fMaxY, fMaxZ));

    CTimeCycle::AddOne(bBox, farClip, index, fPercentage, fRange, fLODMult);
}

void CFileLoader::LoadStuntJump(const char *pLine)
{
    float fCamX, fCamY, fCamZ;
    float fStartMinX, fStartMinY, fStartMinZ;
    float fStartMaxX, fStartMaxY, fStartMaxZ;
    float fEndMinX, fEndMinY, fEndMinZ;
    float fEndMaxX, fEndMaxY, fEndMaxZ;
    int32 iScore;

    if (sscanf(pLine, "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %d", &fStartMinX, &fStartMinY, &fStartMinZ,
               &fStartMaxX, &fStartMaxY, &fStartMaxZ, &fEndMinX, &fEndMinY, &fEndMinZ, &fEndMaxX, &fEndMaxY, &fEndMaxZ,
               &fCamX, &fCamY, &fCamZ, &iScore) == 16)
    {
        CStuntJumpManager::AddOne(
            CBoundBox(CVector(fStartMinX, fStartMinY, fStartMinZ), CVector(fStartMaxX, fStartMaxY, fStartMaxZ)),
            CBoundBox(CVector(fEndMinX, fEndMinY, fEndMinZ), CVector(fEndMaxX, fEndMaxY, fEndMaxZ)),
            CVector(fCamX, fCamY, fCamZ), iScore);
    }
}

void CFileLoader::LoadCarGenerator(const char *pLine, int32 level)
{
    CFileCarGenerator carGen;

    if (sscanf(pLine, "%f %f %f %f %d %d %d %d %d %d %d %d", &carGen.m_x, &carGen.m_y, &carGen.m_z, &carGen.m_r,
               &carGen.m_modelID, &carGen.m_col1, &carGen.m_col2, &carGen.m_flagVal, &carGen.m_alarmChance,
               &carGen.m_lockedChance, &carGen.m_minDelay, &carGen.m_maxDelay) == 12)
        LoadCarGenerator(&carGen, level);
}

void CFileLoader::LoadPickup(const char *pLine)
{
    float x, y, z;
    int32 type;

    if (sscanf(pLine, "%d %f %f %f", &type, &x, &y, &z) == 4)
    {
        CVector vecSetPos(x, y, z);
        int32 iModeID = -1;

        switch (type)
        {
        case 4:
            iModeID = 331;
            break;
        case 5:
            iModeID = 334;
            break;
        case 6:
            iModeID = 335;
            break;
        case 9:
            iModeID = 333;
            break;
        case 10:
            iModeID = 336;
            break;
        case 11:
            iModeID = 337;
            break;
        case 12:
            iModeID = 338;
            break;
        case 13:
            iModeID = 339;
            break;
        case 14:
            iModeID = 341;
            break;
        case 15:
            iModeID = 344;
            break;
        case 16:
            iModeID = 342;
            break;
        case 17:
            iModeID = 363;
            break;
        case 18:
            iModeID = 346;
            break;
        case 19:
            iModeID = 347;
            break;
        case 20:
            iModeID = 348;
            break;
        case 21:
            iModeID = 349;
            break;
        case 22:
            iModeID = 351;
            break;
        case 23:
            iModeID = 372;
            break;
        case 24:
            iModeID = 352;
            break;
        case 25:
            iModeID = 353;
            break;
        case 26:
            iModeID = 355;
            break;
        case 27:
            iModeID = 356;
            break;
        case 28:
            iModeID = 357;
            break;
        case 29:
            iModeID = 358;
            break;
        case 31:
            iModeID = 361;
            break;
        case 32:
            iModeID = 362;
            break;
        case 33:
            iModeID = 321;
            break;
        case 34:
            iModeID = 322;
            break;
        case 35:
            iModeID = 323;
            break;
        case 36:
            iModeID = 324;
            break;
        case 37:
            iModeID = 325;
            break;
        case 38:
            iModeID = 326;
            break;
        case 39:
            iModeID = 327;
            break;
        case 40:
            iModeID = 328;
            break;
        case 41:
            iModeID = 330;
            break;
        case 43:
            iModeID = 343;
            break;
        case 44:
            iModeID = 362;
            break;
        case 45:
            iModeID = 351;
            break;
        case 46:
            iModeID = 359;
            break;
        case 47:
            iModeID = 360;
            break;
        case 48:
            iModeID = 364;
            break;
        case 49:
            iModeID = 365;
            break;
        case 50:
            iModeID = 366;
            break;
        case 51:
            iModeID = 367;
            break;
        case 52:
            iModeID = 368;
            break;
        case 53:
            iModeID = 369;
            break;
        case 54:
            iModeID = 370;
            break;
        case 55:
            iModeID = 371;
            break;
        }

        if (iModeID != -1)
            CPickups::GenerateNewOne(vecSetPos, iModeID, PICKUP_ON_STREET, 0, 0, false, NULL);
    }
}

void CFileLoader::LoadZone(const char *pLine)
{
    char name[21];
    char text_label[10];
    RwV3d min, max;
    int32 type;
    int32 level;

    if (sscanf(pLine, "%s %d %f %f %f %f %f %f %d %s", name, &type, &min.x, &min.y, &min.z, &max.x, &max.y, &max.z,
               &level, text_label) == 10)
        CTheZones::CreateZone(name, (eZoneType)type, min.x, min.y, min.z, max.x, max.y, max.z, (eLevelName)level,
                              text_label);
}

void CFileLoader::LoadCullZone(const char *pLine)
{
    CVector posn;
    float Vec1X, Vec1Y, MinZ, Vec2X, Vec2Y, MaxZ;
    int32 Flags;
    int32 wantedLevelDrop = 0;
    float MirrorNormalX, MirrorNormalY, MirrorNormalZ, MirrorV;

    if (sscanf(pLine, "%f %f %f %f %f %f %f %f %f %d %f %f %f %f", &posn.x, &posn.y, &posn.z, &Vec1X, &Vec1Y, &MinZ,
               &Vec2X, &Vec2Y, &MaxZ, &Flags, &MirrorNormalX, &MirrorNormalY, &MirrorNormalZ, &MirrorV) == 14)
    {
        CCullZones::AddMirrorAttributeZone(posn, Vec1X, Vec1Y, MinZ, Vec2X, Vec2Y, MaxZ, Flags, MirrorV, MirrorNormalX,
                                           MirrorNormalY, MirrorNormalZ);
    }
    else
    {
        sscanf(pLine, "%f %f %f %f %f %f %f %f %f %d %d", &posn.x, &posn.y, &posn.z, &Vec1X, &Vec1Y, &MinZ, &Vec2X,
               &Vec2Y, &MaxZ, &Flags, &wantedLevelDrop);
        CCullZones::AddCullZone(posn, Vec1X, Vec1Y, MinZ, Vec2X, Vec2Y, MaxZ, Flags, wantedLevelDrop);
    }
}

void CFileLoader::LoadOcclusionVolume(const char *pLine, const char *pFilename)
{
    CVector posn;
    float width, length, height;
    float zRot, yRot = 0.0f, xRot = 0.0f;
    Int32 flags = 0;

    sscanf(pLine, "%f %f %f %f %f %f %f %f %f %d ", &posn.x, &posn.y, &posn.z, &width, &length, &height, &zRot, &yRot,
           &xRot, &flags);

    posn.z += height * 0.5f;

    bool bInterior = false;

    Int32 StrLength = strlen(pFilename);
    if (pFilename[StrLength - 7] == 'i' && pFilename[StrLength - 6] == 'n' && pFilename[StrLength - 5] == 't')
        bInterior = true;

    COcclusion::AddOne(posn.x, posn.y, posn.z, width, length, height, zRot, yRot, xRot, flags, bInterior);
}

void CFileLoader::LoadAudioZone(const char *pLine)
{
    char Name[16];
    Int32 Sound, Active;
    float MinCoorsX, MinCoorsY, MinCoorsZ;
    float MaxCoorsX, MaxCoorsY, MaxCoorsZ;
    float Range;

    if (sscanf(pLine, "%s %d %d %f %f %f %f %f %f", Name, &Sound, &Active, &MinCoorsX, &MinCoorsY, &MinCoorsZ,
               &MaxCoorsX, &MaxCoorsY, &MaxCoorsZ) == 9)
    {
        CAudioZones::RegisterAudioBox(Name, Sound, Active != 0, MinCoorsX, MinCoorsY, MinCoorsZ, MaxCoorsX, MaxCoorsY,
                                      MaxCoorsZ);
    }
    else
    {
        sscanf(pLine, "%s %d %d %f %f %f %f", Name, &Sound, &Active, &MinCoorsX, &MinCoorsY, &MinCoorsZ, &Range);
        CAudioZones::RegisterAudioSphere(Name, Sound, Active != 0, MinCoorsX, MinCoorsY, MinCoorsZ, Range);
    }
}

void CFileLoader::LoadCollisionFile(const char *pFilename, uint8 level)
{
    static uint8 tempBuffer[32768];
    ColTag tag;
    u_native fileId;
    CBaseModelInfo *pModel;
    char colModelName[24];
    int32 iCollType;

    fileId = CFileMgr::OpenFile(pFilename, "rb");

    while (CFileMgr::ReadEndian(fileId, &tag, 1))
    {
        switch (*(uint32 *)tag.tag)
        {
        case 0x4c4c4f43:  // "COLL"
            iCollType = 0;
            break;
        case 0x324c4f43:  // "COL2"
            iCollType = 1;
            break;
        case 0x334c4f43:  // "COL3"
            iCollType = 2;
            break;
        }

        CFileMgr::ReadBytes(fileId, colModelName, 24);
        CFileMgr::Read_old(fileId, (char *)tempBuffer, tag.size - 24);

        pModel = CModelInfo::GetModelInfo(colModelName, NULL);
        if (pModel && pModel->DoesItOwnTheColModel())
        {
            CColModel *pColModel = &pModel->GetColModel();
            if (!pModel->HasColModel())
            {
                CColModel *pColModel = new CColModel;
                pModel->SetColModel(pColModel, true);
            }

            switch (iCollType)
            {
            case 0:
                LoadCollisionModel(tempBuffer, *pColModel, colModelName);
                break;
            case 1:
                LoadCollisionModelVer2(tempBuffer, tag.size - 24, *pColModel, colModelName);
                break;
            case 2:
                LoadCollisionModelVer3(tempBuffer, tag.size - 24, *pColModel, colModelName);
                break;
            }

            pColModel->SetLevel(level);
        }
    }

    CFileMgr::CloseFile(fileId);
}

bool CFileLoader::LoadCollisionFileFirstTime(uint8 *pBuffer, uint32 size, uint8 level)
{
    ColTag tag;
    CBaseModelInfo *pModel = NULL;
    char colModelName[24];
    int32 index;
    int32 iCollType;

    while (size > 8)
    {
        memcpy(&tag, pBuffer, sizeof(ColTag));
        pBuffer += sizeof(ColTag);

        switch (*(uint32 *)tag.tag)
        {
        case 0x4c4c4f43:  // "COLL"
            iCollType = 0;
            break;
        case 0x324c4f43:  // "COL2"
            iCollType = 1;
            break;
        case 0x334c4f43:  // "COL3"
            iCollType = 2;
            break;
        default:
            return true;
        }

        memcpy(colModelName, pBuffer, 22);
        {
            uint16 index16 = *(uint16 *)(pBuffer + 22);
            index = index16;
            pBuffer += 24;
            size -= sizeof(ColTag) + 24;

            if (index16 < 20000)
                pModel = CModelInfo::GetModelInfo(index16);

            if (pModel == NULL || pModel->GetHashKey() != CKeyGen::GetUppercaseKey(colModelName))
                pModel = CModelInfo::GetModelInfo(colModelName, &index);

            if (pModel)
            {
                CColStore::IncludeModelIndex(level, index);

                if (pModel->DoesItOwnTheColModel())
                {
                    CColModel *pColModel = new CColModel;

                    switch (iCollType)
                    {
                    case 0:
                        LoadCollisionModel(pBuffer, *pColModel, colModelName);
                        break;
                    case 1:
                        LoadCollisionModelVer2(pBuffer, tag.size - 24, *pColModel, colModelName);
                        break;
                    case 2:
                        LoadCollisionModelVer3(pBuffer, tag.size - 24, *pColModel, colModelName);
                        break;
                    }

                    pColModel->SetLevel(level);
                    pModel->SetColModel(pColModel, true);
                    CColAccel::addCacheCol(index, *pColModel);
                }
            }
        }

        pBuffer += tag.size - 24;
        size -= tag.size - 24;
    }

    return true;
}

void ScaleLODDistance(uint16 index)
{
    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(index);
    if (pModelInfo)
        pModelInfo->SetLodDistance(pModelInfo->GetLodDistance() * 1.5f);
}

void MatchModelStringUint16(char *pName, UInt16 ModelIndex)
{
}

void CStreaming::Init()
{
    Init2();
}

void CStreaming::LoadCdDirectory()
{
    int32 prevModel;
    int32 i;

    ms_imageOffsets[0] = 0;
    for (i = 1; i < 6; i++)
        ms_imageOffsets[i] = -1;

    for (i = 0; i < 8; i++)
    {
        if (ms_files[i].m_name[0] == '\0')
            break;
        if (ms_files[i].m_bRegister)
            LoadCdDirectory(ms_files[i].m_name, i);
        CLoadingScreen::Pump();
    }

    ms_lastImageRead = 0;
    ms_imageSize /= 2048;
}

struct RemapInfo
{
    const char *name;
    const char *texture;
};

void CVehicleModelInfo::SetupCommonData()
{
    LoadVehicleColours();
    CLoadingScreen::NewChunkLoaded();

    LoadVehicleUpgrades();
    CLoadingScreen::NewChunkLoaded();

    LoadEnvironmentMaps();
    CLoadingScreen::NewChunkLoaded();

    int32 txdSlot = CTxdStore::FindTxdSlot("vehicle");
    if (txdSlot == -1)
        txdSlot = CTxdStore::AddTxdSlot("vehicle", "txd", true);
    CTxdStore::LoadTxd(txdSlot, "MODELS\\GENERIC\\VEHICLE.TXD");
    CTxdStore::AddRef(txdSlot);

    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(txdSlot, NULL);
    ms_pLightsTexture = RwTextureRead("vehiclelights128", NULL);
    ms_pLightsOnTexture = RwTextureRead("vehiclelightson128", NULL);
    CTxdStore::PopCurrentTxd();

    CLoadingScreen::NewChunkLoaded();

    CVehicleStructure::m_pInfoPool = new CPool<CVehicleStructure, CVehicleStructure>(50, "VehicleStruct");

    CCarFXRenderer::InitialiseDirtTexture();

    static const RemapInfo infos[36] = {
        {"blade", "blade92body256a"},       {"blade", "blade92body256b"},       {"blade", "blade92body256c"},
        {"broadway", "broadway92body256a"}, {"broadway", "broadway92body256b"}, {"camper", "camper1"},
        {"elegy", "elegy1body256"},         {"elegy", "elegy2body256"},         {"elegy", "elegy3body256"},
        {"flash", "flash1body256"},         {"flash", "flash2body256"},         {"flash", "flash3body256"},
        {"jester", "jester1body256"},       {"jester", "jester2body256"},       {"jester", "jester3body256"},
        {"remingtn", "remington1body"},     {"remingtn", "remington2body"},     {"remingtn", "remington3body"},
        {"savanna", "savanna92body256a"},   {"savanna", "savanna92body256b"},   {"savanna", "savanna92body256c"},
        {"slamvan", "slamvan8bit2561"},     {"slamvan", "slamvan8bit2562"},     {"slamvan", "slamvan8bit2563"},
        {"stratum", "stratum1body256"},     {"stratum", "stratum2body256"},     {"stratum", "stratum3body256"},
        {"sultan", "sultan1body"},          {"sultan", "sultan2body256"},       {"sultan", "sultan3body256"},
        {"tornado", "tornado92body256a"},   {"tornado", "tornado92body256b"},   {"tornado", "tornado92body256c"},
        {"uranus", "uranus1body256"},       {"uranus", "Uranus2body256"},       {"uranus", "Uranus3body256"},
    };

    for (int i = 0; i < 36; i++)
    {
        CBaseModelInfo *pModel = CModelInfo::GetModelInfo(infos[i].name, 400, 630);
        ((CVehicleModelInfo *)pModel)->AddRemap(infos[i].texture);
    }
}

RwTexture *CreateCarColourTexture(uint8 r, uint8 g, uint8 b)
{
    RwImage *pImage = RwImageCreate(2, 2, 32);
    int32 w, h, d, f;
    uint8 *pPixels = (uint8 *)CMemoryMgr::Malloc(16);

    for (int32 i = 0; i < 4; i++)
    {
        pPixels[i * 4 + 0] = r;
        pPixels[i * 4 + 1] = g;
        pPixels[i * 4 + 2] = b;
        pPixels[i * 4 + 3] = 255;
    }

    pImage->stride = 8;
    pImage->cpPixels = pPixels;

    RwImageFindRasterFormat(pImage, rwRASTERTYPETEXTURE, &w, &h, &d, &f);

    RwRaster *pRaster = RwRasterCreate(w, h, d, f);

    RwRasterSetFromImage(pRaster, pImage);

    RwImageDestroy(pImage);
    CMemoryMgr::Free(pPixels);

    RwTexture *pTexture = RwTextureCreate(pRaster);

    return pTexture;
}

void CVehicleModelInfo::LoadVehicleUpgrades()
{
    enum ModLoadingState
    {
        LOADING_NOTHING,
        LOADING_LINKS,
        LOADING_MODS,
        LOADING_WHEELS,
    };

    ModLoadingState loadingState = LOADING_NOTHING;
    char *pLine;
    static const char whitespace[] = " \t,";
    u_native fd;
    char *pToken;
    int32 i;

    fd = CFileMgr::OpenFile("DATA\\CARMODS.DAT", "r");

    for (i = 0; i < 4; i++)
        ms_numWheelUpgrades[i] = 0;

    for (pLine = CFileLoader::LoadLine(fd); pLine; pLine = CFileLoader::LoadLine(fd))
    {
        if (*pLine == '\0' || *pLine == '#')
            continue;

        if (loadingState == LOADING_NOTHING)
        {
            if (!strncmp("link", pLine, 4))
                loadingState = LOADING_LINKS;
            else if (!strncmp("mods", pLine, 4))
                loadingState = LOADING_MODS;
            else if (!strncmp("wheel", pLine, 5))
                loadingState = LOADING_WHEELS;
        }
        else
        {
            if (!strncmp("end", pLine, 3))
                loadingState = LOADING_NOTHING;

            switch (loadingState)
            {
            case LOADING_MODS:
                pToken = strtok(pLine, whitespace);
                if (pToken)
                {
                    int32 index = -1;
                    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(pToken, &index);

                    i = 0;
                    for (pToken = strtok(NULL, whitespace); pToken; pToken = strtok(NULL, whitespace))
                    {
                        CAtomicModelInfo *pUpgradeInfo = (CAtomicModelInfo *)CModelInfo::GetModelInfo(pToken, &index);
                        pUpgradeInfo->SetupVehicleUpgradeFlags(pToken);
                        ((CVehicleModelInfo *)pModelInfo)->SetVehicleUpgrade(i++, index);
                    }

                    CAtomicModelInfo *pUpgradeInfo = (CAtomicModelInfo *)CModelInfo::GetModelInfo("hydralics", &index);
                    pUpgradeInfo->SetupVehicleUpgradeFlags("hydralics");
                    ((CVehicleModelInfo *)pModelInfo)->SetVehicleUpgrade(i++, index);
                    pUpgradeInfo = (CAtomicModelInfo *)CModelInfo::GetModelInfo("stereo", &index);
                    pUpgradeInfo->SetupVehicleUpgradeFlags("stereo");
                    ((CVehicleModelInfo *)pModelInfo)->SetVehicleUpgrade(i++, index);
                }
                break;
            case LOADING_LINKS:
            {
                int32 id1 = -1, id2 = -1;
                pToken = strtok(pLine, whitespace);
                if (pToken)
                {
                    CAtomicModelInfo *pUpgradeInfo = (CAtomicModelInfo *)CModelInfo::GetModelInfo(pToken, &id1);
                    pUpgradeInfo->SetupVehicleUpgradeFlags(pToken);
                    pToken = strtok(NULL, whitespace);
                    pUpgradeInfo = (CAtomicModelInfo *)CModelInfo::GetModelInfo(pToken, &id2);
                    pUpgradeInfo->SetupVehicleUpgradeFlags(pToken);
                    ms_linkedUpgrades.AddUpgradeLink(id1, id2);
                }
                break;
            }
            case LOADING_WHEELS:
            {
                int32 wheelClass;
                int32 index = -1;
                sscanf(pLine, "%d", &wheelClass);
                strtok(pLine, whitespace);
                for (pToken = strtok(NULL, whitespace); pToken; pToken = strtok(NULL, whitespace))
                {
                    CAtomicModelInfo *pWheelInfo = (CAtomicModelInfo *)CModelInfo::GetModelInfo(pToken, &index);
                    pWheelInfo->SetupVehicleUpgradeFlags(pToken);
                    AddWheelUpgrade(wheelClass, index);
                }
                break;
            }
            }
        }
    }

    CFileMgr::CloseFile(fd);
}

Int32 CPopulation::FindPedRaceFromName(char *NameString)
{
    for (int32 CharToInspect = 0; CharToInspect < 2; CharToInspect++)
    {
        char C = NameString[CharToInspect];

        if (C >= 'a' && C <= 'z')
            C += 'A' - 'a';

        switch (C)
        {
        case 'B':
            return 1;
        case 'W':
            return 2;
        case 'I':
        case 'O':
            return 3;
        case 'H':
            return 4;
        }
    }
    return 0;
}
