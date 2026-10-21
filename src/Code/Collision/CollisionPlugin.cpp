#include "CollisionPlugin.h"
#include "ColModel.h"
#include "../Core/FileLoader.h"
#include "../ModelInfo/ClumpModelInfo.h"
#include "../RwStuff/MemoryMgr.h"
#include "../../RWMBR/SDK/src/plcore/bastream.h"
#include "../../RWMBR/SDK/world/baclump.h"

// defined in osw.cpp
extern int PC_Scratch[16384];

static CClumpModelInfo *gpCollisionModelInfo;

void *ClumpCollisionConstructor(void *object, int32 offsetInObject, int32 sizeInObject)
{
    return object;
}

void *ClumpCollisionCopyConstructor(void *dstObject, const void *srcObject, int32 offsetInObject, int32 sizeInObject)
{
    return dstObject;
}

void *ClumpCollisionDestructor(void *object, int32 offsetInObject, int32 sizeInObject)
{
    return object;
}

static RwStream *ClumpCollisionStreamRead(RwStream *stream, int32 binaryLength, void *object, int32 offsetInObject,
                                          int32 sizeInObject)
{
    CMemoryMgr::LockScratchPad();

    RwStreamRead(stream, PC_Scratch, binaryLength);

    CColModel *pColModel = new CColModel;

    // the file's four-character tag, read as a little-endian word
    switch (PC_Scratch[0])
    {
    case 0x4C4C4F43:  // "COLL"
        CFileLoader::LoadCollisionModel((uint8 *)&PC_Scratch[8], *pColModel, NULL);
        break;
    case 0x324C4F43:  // "COL2"
        CFileLoader::LoadCollisionModelVer2((uint8 *)&PC_Scratch[8], PC_Scratch[1] - 24, *pColModel, NULL);
        break;
    case 0x334C4F43:  // "COL3"
        CFileLoader::LoadCollisionModelVer3((uint8 *)&PC_Scratch[8], PC_Scratch[1] - 24, *pColModel, NULL);
        break;
    default:
        CFileLoader::LoadCollisionModel((uint8 *)PC_Scratch, *pColModel, NULL);
        break;
    }

    pColModel->MakeMultipleAlloc();

    gpCollisionModelInfo->SetColModel(pColModel, true);
    gpCollisionModelInfo->SetCollisionWasStreamedWithModel(true);

    CMemoryMgr::ReleaseScratchPad();

    return stream;
}

static RwStream *ClumpCollisionStreamWrite(RwStream *stream, int32 binaryLength, const void *object,
                                           int32 offsetInObject, int32 sizeInObject)
{
    return stream;
}

static int32 ClumpCollisionStreamGetSize(const void *object, int32 offsetInObject, int32 sizeInObject)
{
    return -1;
}

bool CCollisionPlugin::PluginAttach()
{
    RpClumpRegisterPlugin(0, 0x253F2FA, ClumpCollisionConstructor, ClumpCollisionDestructor,
                          ClumpCollisionCopyConstructor);

    RpClumpRegisterPluginStream(0x253F2FA, ClumpCollisionStreamRead, ClumpCollisionStreamWrite,
                                ClumpCollisionStreamGetSize);

    return true;
}

void CCollisionPlugin::SetModelInfo(CClumpModelInfo *pModelInfo)
{
    gpCollisionModelInfo = pModelInfo;
}
