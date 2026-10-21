// Partial: declarations are added as decompiled units need them.
#pragma once

#include "Endianness.h"
#include "dma.h"
#include "../../OSWrapper/arch64define.h"

class CEntity;

class CFileObjectInstance
{
public:
    float posx;
    float posy;
    float posz;
    float quatx;
    float quaty;
    float quatz;
    float quatw;
    int32 instanceIndex;
    union
    {
        int32 areaCodeAndFlags;
        struct
        {
            int32 areacode : 8;
            int32 flags : 24;
        } aaf;
    };
    int32 lodIndex;
};

class CFileCarGenerator
{
public:
    float m_x;
    float m_y;
    float m_z;
    float m_r;
    int32 m_modelID;
    int32 m_col1;
    int32 m_col2;
    int32 m_flagVal;
    int32 m_alarmChance;
    int32 m_lockedChance;
    int32 m_minDelay;
    int32 m_maxDelay;
};

struct CIPLFileBinaryHeader
{
    int16 iNumObjectInstance;
    int16 iNumMultiBuilding;
    int16 iNumZone;
    int16 iNumCullZone;
    int16 iNumOcclusionVolume;
    int16 iNumEntryExit;
    int16 iNumGarage;
    int16 iNumPickup;
    int16 iNumCarGenerator;
    int16 iNumStuntJump;
    int16 iNumTimeCyclesMod;
    int16 iNumPath;
    CFileObjectInstance *pObjectInstances;
    void *pMultiBuildings;
    void *pZones;
    void *pCullZones;
    void *pOcclusionVolumes;
    void *pEntryExits;
    void *pGarages;
    void *pPickups;
    CFileCarGenerator *pCarGenerators;
    void *pStuntJumps;
    void *pTimeCyclesMods;
    void *pPaths;
};

class CColModel;

class CFileLoader
{
public:
    static char *LoadLine(u_native fid);
    static char *LoadLine(uint8 **ppData, int32 &size);
    static CEntity *LoadObjectInstance(const char *pLine);
    static CEntity *LoadObjectInstance(CFileObjectInstance *pObject, const char *pName);
    static void LoadCarGenerator(CFileCarGenerator *pFileCarGen, int32 level);
    static void LoadCollisionModel(uint8 *p, CColModel &colModel, const char *pColModelName);
    static void LoadCollisionModelVer2(uint8 *pData, uint32 size, CColModel &colModel, const char *pColModelName);
    static void LoadCollisionModelVer3(uint8 *pData, uint32 size, CColModel &colModel, const char *pColModelName);
    static void LoadCollisionFile(const char *pFilename, uint8 level);
    static bool LoadCollisionFile(uint8 *pBuffer, uint32 size, uint8 level);
    static bool LoadCollisionFileFirstTime(uint8 *pBuffer, uint32 size, uint8 level);
};
