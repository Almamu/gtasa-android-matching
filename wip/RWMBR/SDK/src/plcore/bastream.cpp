// Not matching yet: 8 of 9 functions match.
// - RwStreamClose: 4 bytes short; the memory case's stores into the RwMemory are branched over in ours, if-converted
//   (itttt ne) in the original, with returnValue = TRUE materialised again in that block; where returnValue is set
//   (declaration, each case) makes no difference.
#include "bastream.h"
#include "baerr.h"
#include "balibtyp.h"
#include "batype.h"
#include "rwdbgerr.h"

#include <stdio.h>
#include <string.h>

#define RWSTREAMGLOBAL(var) (RWPLUGINOFFSET(rwStreamGlobals, RwEngineInstance, streamModule.globalsOffset)->var)

// RenderWare's (not in the DWARF): a memory stream grows by at least this much
#define rwSTREAMSTACKSIZE 512

static RwModuleInfo streamModule;

static RwInt32 _rwStreamFreeListBlockSize = 16;
static RwInt32 _rwStreamFreeListPreallocBlocks = 1;
static RwFreeList _rwStreamFreeList;

void RwStreamSetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rwStreamFreeListBlockSize = blockSize;
    _rwStreamFreeListPreallocBlocks = numBlocksToPrealloc;
}

void *_rwStreamModuleOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    streamModule.globalsOffset = offset;

    RWSTREAMGLOBAL(streamFreeList) =
        RwFreeListCreateAndPreallocateSpace(sizeof(RwStream), _rwStreamFreeListBlockSize, sizeof(RwUInt32),
                                            _rwStreamFreeListPreallocBlocks, &_rwStreamFreeList);
    if (!RWSTREAMGLOBAL(streamFreeList))
    {
        return NULL;
    }

    streamModule.numInstances++;

    return instance;
}

void *_rwStreamModuleClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWSTREAMGLOBAL(streamFreeList))
    {
        RwFreeListDestroy(RWSTREAMGLOBAL(streamFreeList));
    }

    streamModule.numInstances--;

    return instance;
}

static RwStream *StreamFileInitialize(RwStream *stream, const void *pData)
{
    if (RwFtell((void *)pData) == -1)
    {
        return NULL;
    }

    stream->Type.file.constfpFile = pData;

    return stream;
}

static RwStream *StreamFileNameInitialize(RwStream *stream, RwStreamAccessType accessType, const void *pData)
{
    void *fp;

    switch (accessType)
    {
    case rwSTREAMREAD:
        fp = RwFopen((const RwChar *)pData, "rb");
        break;
    case rwSTREAMWRITE:
        fp = RwFopen((const RwChar *)pData, "wb");
        break;
    case rwSTREAMAPPEND:
        fp = RwFopen((const RwChar *)pData, "ab");
        break;
    default:
        RWERROR((E_RW_INVSTREAMACCESSTYPE));
        return NULL;
    }

    if (!fp)
    {
        return NULL;
    }

    stream->Type.file.fpFile = fp;

    return stream;
}

static RwStream *StreamMemoryInitialize(RwStream *stream, RwStreamAccessType accessType, const void *pData)
{
    const RwMemory *memory = (const RwMemory *)pData;

    switch (accessType)
    {
    case rwSTREAMREAD:
        stream->Type.memory.position = 0;
        stream->Type.memory.nSize = memory->length;
        stream->Type.memory.memBlock = memory->start;
        break;
    case rwSTREAMWRITE:
        stream->Type.memory.position = 0;
        stream->Type.memory.nSize = 0;
        stream->Type.memory.memBlock = NULL;
        break;
    case rwSTREAMAPPEND:
        stream->Type.memory.position = memory->length;
        stream->Type.memory.nSize = memory->length;
        stream->Type.memory.memBlock = memory->start;
        break;
    default:
        RWERROR((E_RW_INVSTREAMACCESSTYPE));
        return NULL;
    }

    return stream;
}

static RwStream *StreamCustomInitialize(RwStream *stream, const void *pData)
{
    memcpy(&stream->Type.custom, pData, sizeof(RwStreamCustom));

    return stream;
}

RwStream *_rwStreamInitialize(RwStream *stream, RwBool rwOwned, RwStreamType type, RwStreamAccessType accessType,
                              const void *pData)
{
    if (!stream)
    {
        return NULL;
    }

    stream->type = type;
    stream->accessType = accessType;
    stream->rwOwned = rwOwned;

    switch (type)
    {
    case rwSTREAMFILE:
        stream = StreamFileInitialize(stream, pData);
        break;
    case rwSTREAMFILENAME:
        stream = StreamFileNameInitialize(stream, accessType, pData);
        break;
    case rwSTREAMMEMORY:
        stream = StreamMemoryInitialize(stream, accessType, pData);
        break;
    case rwSTREAMCUSTOM:
        stream = StreamCustomInitialize(stream, pData);
        break;
    default:
        RWERROR((E_RW_INVSTREAMTYPE));
        return NULL;
    }

    return stream;
}

RwUInt32 RwStreamRead(RwStream *stream, void *buffer, RwUInt32 length)
{
    switch (stream->type)
    {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME:
    {
        void *fp = stream->Type.file.fpFile;
        RwUInt32 bytesRead = RwFread(buffer, 1, length, fp);

        if (bytesRead != length)
        {
            if (RwFeof(fp))
            {
                RWERROR((E_RW_ENDOFSTREAM));
            }
            else
            {
                RWERROR((E_RW_READ));
            }

            return bytesRead;
        }

        return length;
    }
    case rwSTREAMMEMORY:
    {
        RwUInt32 bytesLeft = stream->Type.memory.nSize - stream->Type.memory.position;

        if (bytesLeft < length)
        {
            RWERRORCORE((E_RW_ENDOFSTREAM));
            length = bytesLeft;
        }

        memcpy(buffer, stream->Type.memory.memBlock + stream->Type.memory.position, length);
        stream->Type.memory.position += length;

        return length;
    }
    case rwSTREAMCUSTOM:
        return stream->Type.custom.sfnread(stream->Type.custom.data, buffer, length);
    default:
        RWERROR((E_RW_INVSTREAMTYPE));
        return 0;
    }
}

RwStream *RwStreamWrite(RwStream *stream, const void *buffer, RwUInt32 length)
{
    switch (stream->type)
    {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME:
        if (RwFwrite(buffer, 1, length, stream->Type.file.fpFile) != length)
        {
            RWERROR((E_RW_WRITE));
            return NULL;
        }

        return stream;
    case rwSTREAMMEMORY:
        if (!stream->Type.memory.memBlock)
        {
            stream->Type.memory.memBlock = (RwUInt8 *)RwMalloc(rwSTREAMSTACKSIZE, 0);
            if (!stream->Type.memory.memBlock)
            {
                RWERROR((E_RW_NOMEM, rwSTREAMSTACKSIZE));
                return NULL;
            }

            stream->Type.memory.nSize = rwSTREAMSTACKSIZE;
        }

        if ((stream->Type.memory.nSize - stream->Type.memory.position) < length)
        {
            RwUInt32 newSize = stream->Type.memory.nSize + ((length > rwSTREAMSTACKSIZE) ? length : rwSTREAMSTACKSIZE);
            RwUInt8 *newBlock = (RwUInt8 *)RwRealloc(stream->Type.memory.memBlock, newSize, 0);

            if (!newBlock)
            {
                RWERROR((E_RW_NOMEM, newSize - stream->Type.memory.nSize));
                return NULL;
            }

            stream->Type.memory.nSize = newSize;
            stream->Type.memory.memBlock = newBlock;
        }

        memcpy(stream->Type.memory.memBlock + stream->Type.memory.position, buffer, length);
        stream->Type.memory.position += length;

        return stream;
    case rwSTREAMCUSTOM:
        if (!stream->Type.custom.sfnwrite(stream->Type.custom.data, buffer, length))
        {
            return NULL;
        }

        return stream;
    default:
        RWERROR((E_RW_INVSTREAMTYPE));
        return NULL;
    }
}

RwStream *RwStreamSkip(RwStream *stream, RwUInt32 offset)
{
    if (offset == 0)
    {
        return stream;
    }

    switch (stream->type)
    {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME:
    {
        void *fp = stream->Type.file.fpFile;

        if (RwFseek(fp, offset, SEEK_CUR))
        {
            if (RwFeof(fp))
            {
                RWERROR((E_RW_ENDOFSTREAM));
            }

            return NULL;
        }

        return stream;
    }
    case rwSTREAMMEMORY:
        if (offset + stream->Type.memory.position > stream->Type.memory.nSize)
        {
            stream->Type.memory.position = stream->Type.memory.nSize;
            RWERROR((E_RW_ENDOFSTREAM));
            return NULL;
        }

        stream->Type.memory.position += offset;

        return stream;
    case rwSTREAMCUSTOM:
        if (!stream->Type.custom.sfnskip(stream->Type.custom.data, offset))
        {
            return NULL;
        }

        return stream;
    default:
        RWERROR((E_RW_INVSTREAMTYPE));
        return NULL;
    }
}

RwBool RwStreamClose(RwStream *stream, void *pData)
{
    RwBool returnValue;

    switch (stream->type)
    {
    case rwSTREAMFILE:
        returnValue = TRUE;
        break;
    case rwSTREAMFILENAME:
        returnValue = (RwFclose(stream->Type.file.fpFile) == 0);
        break;
    case rwSTREAMMEMORY:
        returnValue = TRUE;

        if (pData && stream->accessType != rwSTREAMREAD)
        {
            ((RwMemory *)pData)->start = stream->Type.memory.memBlock;
            ((RwMemory *)pData)->length = stream->Type.memory.position;
        }
        break;
    case rwSTREAMCUSTOM:
        if (stream->Type.custom.sfnclose)
        {
            stream->Type.custom.sfnclose(stream->Type.custom.data);
        }

        returnValue = TRUE;
        break;
    default:
        RWERROR((E_RW_INVSTREAMTYPE));
        return FALSE;
    }

    if (stream->rwOwned)
    {
        RwFreeListFree(RWSTREAMGLOBAL(streamFreeList), stream);
    }

    return returnValue;
}

RwStream *RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void *pData)
{
    RwStream *stream = (RwStream *)RwFreeListAlloc(RWSTREAMGLOBAL(streamFreeList), 0);

    if (!_rwStreamInitialize(stream, TRUE, type, accessType, pData))
    {
        RwFreeListFree(RWSTREAMGLOBAL(streamFreeList), stream);
        return NULL;
    }

    return stream;
}
