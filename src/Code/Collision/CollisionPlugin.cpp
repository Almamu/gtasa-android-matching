#include "CollisionPlugin.h"
#include "ColModel.h"
#include "../Core/FileLoader.h"
#include "../ModelInfo/ClumpModelInfo.h"
#include "../RwStuff/MemoryMgr.h"
#include "../../RWMBR/SDK/src/plcore/bastream.h"
#include "../../RWMBR/SDK/world/baclump.h"

// defined in osw.cpp
extern int PC_Scratch[16384];

// the plugin's RenderWare ID: Rockstar's vendor ID (0x253F2) and plugin 0xFA; name ours, not the original's (unconfirmed)
#define rwID_COLLISIONPLUGIN 0x253F2FA

static CClumpModelInfo *gpCollisionModelInfo;

// a collision model's header in the stream
typedef struct
{
    char tag[4];
    int32 size;
    char name[24];
} ColTag;

// a tag's four characters as the little-endian word the stream's tag is read as, built from the string at compile time
// (as FileLoader.cpp's); name ours, not the original's (unconfirmed)
static constexpr uint32 MakeColTag(const char *tag)
{
    return (uint32)(uint8)tag[0] | (uint32)(uint8)tag[1] << 8 | (uint32)(uint8)tag[2] << 16 |
           (uint32)(uint8)tag[3] << 24;
}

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

static RwStream *ClumpCollisionStreamRead(RwStream *pStream, RwInt32 len, void *pData, RwInt32 offset, RwInt32 size)
{
    CMemoryMgr::LockScratchPad();

    uint8 *pBuffer = (uint8 *)PC_Scratch;
    RwStreamRead(pStream, pBuffer, len);

    CColModel *pColModel = new CColModel;

    // the header: a four-character tag (read as a little-endian word), the size of what follows, the model's name
    // (22 bytes) and ID (2), then the model; without a known tag the whole buffer is passed to the first version's
    // loader
    int32 iCollType;
    ColTag *pColTag = (ColTag *)pBuffer;

    switch (*(int32 *)pColTag->tag)
    {
    case MakeColTag("COLL"):
        CFileLoader::LoadCollisionModel(pBuffer + sizeof(ColTag), *pColModel, NULL);
        break;
    case MakeColTag("COL2"):
        CFileLoader::LoadCollisionModelVer2(pBuffer + sizeof(ColTag), pColTag->size - 24, *pColModel, NULL);
        break;
    case MakeColTag("COL3"):
        CFileLoader::LoadCollisionModelVer3(pBuffer + sizeof(ColTag), pColTag->size - 24, *pColModel, NULL);
        break;
    default:
        CFileLoader::LoadCollisionModel(pBuffer, *pColModel, NULL);
        break;
    }

    pColModel->MakeMultipleAlloc();

    gpCollisionModelInfo->SetColModel(pColModel, true);
    gpCollisionModelInfo->SetCollisionWasStreamedWithModel(true);

    CMemoryMgr::ReleaseScratchPad();

    return pStream;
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
    RpClumpRegisterPlugin(0, rwID_COLLISIONPLUGIN, ClumpCollisionConstructor, ClumpCollisionDestructor,
                          ClumpCollisionCopyConstructor);

    RpClumpRegisterPluginStream(rwID_COLLISIONPLUGIN, ClumpCollisionStreamRead, ClumpCollisionStreamWrite,
                                ClumpCollisionStreamGetSize);

    return true;
}

void CCollisionPlugin::SetModelInfo(CClumpModelInfo *pModelInfo)
{
    gpCollisionModelInfo = pModelInfo;
}
