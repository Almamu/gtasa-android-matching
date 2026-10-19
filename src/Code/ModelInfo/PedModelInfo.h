#pragma once

#include "../Animation/AnimManagerData.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "ClumpModelInfo.h"
#include "../Peds/PedType.h"
#include "../../RWMBR/SDK/src/batextur.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CColModel;

enum ePedPieceTypes
{
    PED_COL_SPHERE_LEG,
    PED_COL_SPHERE_MID,
    PED_COL_SPHERE_HEAD,
    PED_SPHERE_CHEST,
    PED_SPHERE_MIDSECTION,
    PED_SPHERE_UPPERARM_L,
    PED_SPHERE_UPPERARM_R,
    PED_SPHERE_LEG_L,
    PED_SPHERE_LEG_R,
    PED_SPHERE_HEAD,
};

enum ePedModelInfoFlags
{
    PED_MINFO_FLAG_BUYSDRUGS,
};

typedef struct
{
    char *pName;
    uint32 boneId;
    int32 nPieceType;
    float xOffset;
    float yOffset;
    float zOffset;
    float fRadius;
} colModelNodeInfo;

class CPedModelInfo : public CClumpModelInfo
{
protected:
    static RwObjectNameIdAssocation m_pPedIds[];
    static colModelNodeInfo m_pColNodeInfos[];
    AssocGroupId m_motionAnimGroup;
    ePedType m_defaultPedType;
    ePedStats m_defaultPedStats;
    uint16 m_drivesWhichCars;
    uint16 m_flags;
    CColModel *m_pHitColModel;
    int8 m_radio1;
    int8 m_radio2;
    UInt8 m_Race;
    Int16 m_AudioPedType;
    Int16 m_FirstVoice;
    Int16 m_LastVoice;
    Int16 m_NextVoice;
public:
    CPedModelInfo();
    virtual ~CPedModelInfo();  // vtable 0
    virtual uint8 GetModelType();  // vtable 5
    virtual void SetClump(RpClump *pClump);  // vtable 17
    void SetLowDetailClump(RpClump *);
    virtual void DeleteRwObject();  // vtable 9
    void SetMotionAnimGroup(AssocGroupId grp);
    AssocGroupId GetMotionAnimGroup();
    void SetDefaultPedType(ePedType type);
    ePedType GetDefaultPedType();
    void SetDefaultPedStats(ePedStats nType);
    ePedStats GetDefaultPedStats();
    void AddXtraAtomics(RpClump *pClump);
    void SetCanDriveCars(uint32 drives);
    bool CanPedDriveCars(uint32 type);
    void SetRace(UInt8 Race);
    UInt8 GetRace();
    void SetFlags(uint32 flags);
    bool GetFlag(uint32 type);
    static RwTexture *GetLastFaceTexture();
    void SetFaceTexture(RwTexture *pTexture);
    CColModel *GetHitColModel();
    void SetRadioStations(int32 radio1, int32 radio2);
    int32 GetFirstRadioStation();
    int32 GetSecondRadioStation();
    void CreateHitColModelSkinned(RpClump *pClump);
    CColModel *AnimatePedColModelSkinned(RpClump *pClump);
    CColModel *AnimatePedColModelSkinnedWorld(RpClump *pClump);
    void SetAudioPedType(Int16 apt);
    Int16 GetAudioPedType();
    void SetFirstVoice(Int16 fv);
    Int16 GetFirstVoice();
    void SetLastVoice(Int16 lv);
    Int16 GetLastVoice();
    void SetNextVoice(Int16 nv);
    Int16 GetNextVoice();
    void IncrementVoice();
};
