#include "datblkcb.h"
#include "barwtyp.h"
#include "../../src/plcore/baerr.h"

RwDataBlockMgr *_rwDataBlockMgrCreate()
{
    RwDataBlockMgr *blockMgr = (RwDataBlockMgr *)RwDriverMalloc(sizeof(RwDataBlockMgr));

    if (!blockMgr)
    {
        RWERROR((E_RW_NOMEM, sizeof(RwDataBlockMgr)));
        return NULL;
    }

    blockMgr->dataBlocks = NULL;
    blockMgr->dataBlocksSize = 0;
    blockMgr->dataBlocksLevel = 0;
    blockMgr->dataBlockOffsets = NULL;
    blockMgr->dataBlockOffsetSize = 0;
    blockMgr->numDataBlockEntries = 0;
    blockMgr->sampleNum = 0;
    blockMgr->peakLevel = 0;

    return blockMgr;
}

RwBool _rwDataBlockMgrDestroy(RwDataBlockMgr *blockMgr)
{
    if (blockMgr->dataBlocks)
    {
        RwDriverFree(blockMgr->dataBlocks);
        blockMgr->dataBlocks = NULL;
    }
    blockMgr->dataBlocksSize = 0;
    blockMgr->dataBlocksLevel = 0;

    if (blockMgr->dataBlockOffsets)
    {
        RwDriverFree(blockMgr->dataBlockOffsets);
        blockMgr->dataBlockOffsets = NULL;
    }
    blockMgr->dataBlockOffsetSize = 0;
    blockMgr->numDataBlockEntries = 0;

    RwDriverFree(blockMgr);

    return TRUE;
}

void *_rwDataBlockMgrCreateBlock(RwDataBlockMgr *blockMgr, RwUInt32 nSize, RwDataBlockCallBack callBack)
{
    RwUInt32 blockSize = (nSize + sizeof(RwDataBlockCallBack) + 3) & ~3;
    RwUInt32 newSize = blockMgr->dataBlocksLevel + blockSize;
    RwDataBlockCallBack *block;

    if (newSize > blockMgr->dataBlocksSize)
    {
        RwUInt8 *newBlocks;

        if (blockMgr->dataBlocks)
            newBlocks = (RwUInt8 *)RwDriverRealloc(blockMgr->dataBlocks, newSize);
        else
            newBlocks = (RwUInt8 *)RwDriverMalloc(newSize);

        if (!newBlocks)
        {
            RWERROR((E_RW_NOMEM, newSize));
            return NULL;
        }

        blockMgr->dataBlocks = newBlocks;
        blockMgr->dataBlocksSize = blockMgr->dataBlocksLevel + blockSize;
    }

    if (blockMgr->numDataBlockEntries >= blockMgr->dataBlockOffsetSize)
    {
        RwUInt32 *newOffsets;

        newSize = (blockMgr->dataBlockOffsetSize + 5) * sizeof(RwUInt32);
        if (blockMgr->dataBlockOffsets)
            newOffsets = (RwUInt32 *)RwDriverRealloc(blockMgr->dataBlockOffsets, newSize);
        else
            newOffsets = (RwUInt32 *)RwDriverMalloc(newSize);

        if (!newOffsets)
        {
            RWERROR((E_RW_NOMEM, newSize));
            return NULL;
        }

        blockMgr->dataBlockOffsets = newOffsets;
        blockMgr->dataBlockOffsetSize += 5;
    }

    blockMgr->dataBlockOffsets[blockMgr->numDataBlockEntries] = blockMgr->dataBlocksLevel;
    block = (RwDataBlockCallBack *)(blockMgr->dataBlocks + blockMgr->dataBlocksLevel);
    *block = callBack;
    blockMgr->numDataBlockEntries++;
    blockMgr->dataBlocksLevel += blockSize;

    return block + 1;
}

RwDataBlockMgr *_rwDataBlockMgrRecallBlocks(RwDataBlockMgr *blockMgr, RwRecallDirection direction)
{
    RwUInt32 *offsets = blockMgr->dataBlockOffsets;
    RwUInt32 numEntries = blockMgr->numDataBlockEntries;

    if (direction == rwDIRFIFO)
    {
        while (numEntries--)
        {
            RwDataBlockCallBack *block = (RwDataBlockCallBack *)(blockMgr->dataBlocks + *offsets++);
            (*block)(block + 1);
        }
    }
    else
    {
        while (numEntries)
        {
            RwDataBlockCallBack *block = (RwDataBlockCallBack *)(blockMgr->dataBlocks + offsets[numEntries - 1]);
            (*block)(block + 1);
            numEntries--;
        }
    }

    return blockMgr;
}

RwDataBlockMgr *_rwDataBlockMgrEmptyBlocks(RwDataBlockMgr *blockMgr)
{
    if (blockMgr->dataBlocksLevel > blockMgr->peakLevel)
        blockMgr->peakLevel = blockMgr->dataBlocksLevel;

    blockMgr->sampleNum = (blockMgr->sampleNum + 1) & 63;
    if (!blockMgr->sampleNum)
    {
        if (blockMgr->dataBlocksSize > blockMgr->peakLevel + (blockMgr->peakLevel >> 1))
        {
            RwUInt8 *newBlocks;

            if (blockMgr->peakLevel)
            {
                newBlocks = (RwUInt8 *)RwDriverRealloc(blockMgr->dataBlocks, blockMgr->peakLevel);
                if (newBlocks)
                {
                    blockMgr->dataBlocks = newBlocks;
                    blockMgr->dataBlocksSize = blockMgr->peakLevel;
                }
            }
            else
            {
                RwDriverFree(blockMgr->dataBlocks);
                blockMgr->dataBlocks = NULL;
                blockMgr->dataBlocksSize = blockMgr->peakLevel;
            }
        }
        blockMgr->peakLevel = 0;
    }

    blockMgr->dataBlocksLevel = 0;
    blockMgr->numDataBlockEntries = 0;

    return blockMgr;
}
