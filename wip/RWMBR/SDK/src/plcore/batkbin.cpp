// Not matching yet: 5 of 8 functions match.
// - _rwPluginRegistryGetSize (and its inlined copy in _rwPluginRegistryWriteDataChunks): same size; the original keeps
//   `size += thisSize + rwCHUNKHEADERSIZE` predicated after the `thisSize > 0` test (itt ge), ours speculates the
//   first add before the compare, whatever the form of the sum.
// - _rwPluginRegistryReadDataChunks: 4 bytes short; the ChunkError path shares the NULL return with the other
//   failures in ours (tail merged), the original sets it in its own block, and the always-callback loop is laid out
//   the other way round.
#include "batkreg.h"
#include "babinary.h"
#include "baerr.h"
#include "batype.h"

RwInt32 _rwPluginRegistryAddPluginStream(RwPluginRegistry *reg, RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                         RwPluginDataChunkWriteCallBack writeCB,
                                         RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    RwPluginRegEntry *entry = reg->firstRegEntry;

    while (entry)
    {
        if (entry->pluginID == pluginID)
        {
            break;
        }

        entry = entry->nextRegEntry;
    }

    if (!entry)
    {
        return -1;
    }

    entry->readCB = readCB;
    entry->writeCB = writeCB;
    entry->getSizeCB = getSizeCB;

    return entry->offset;
}

RwInt32 _rwPluginRegistryAddPlgnStrmlwysCB(RwPluginRegistry *reg, RwUInt32 pluginID,
                                           RwPluginDataChunkAlwaysCallBack alwaysCB)
{
    RwPluginRegEntry *entry = reg->firstRegEntry;

    while (entry)
    {
        if (entry->pluginID == pluginID)
        {
            break;
        }

        entry = entry->nextRegEntry;
    }

    if (!entry)
    {
        return -1;
    }

    entry->alwaysCB = alwaysCB;

    return entry->offset;
}

RwInt32 _rwPluginRegistryAddPlgnStrmRightsCB(RwPluginRegistry *reg, RwUInt32 pluginID,
                                             RwPluginDataChunkRightsCallBack rightsCB)
{
    RwPluginRegEntry *entry = reg->firstRegEntry;

    while (entry)
    {
        if (entry->pluginID == pluginID)
        {
            break;
        }

        entry = entry->nextRegEntry;
    }

    if (!entry)
    {
        return -1;
    }

    entry->rightsCB = rightsCB;

    return entry->offset;
}

int ChunkError;

const RwPluginRegistry *_rwPluginRegistryReadDataChunks(const RwPluginRegistry *reg, RwStream *stream, void *object)
{
    RwUInt32 length, version;

    if (RwStreamFindChunk(stream, rwID_EXTENSION, &length, &version))
    {
        if ((version >= rwLIBRARYBASEVERSION) && (version <= rwLIBRARYCURRENTVERSION))
        {
            {
                RwPluginRegEntry *entry;

                while (length > 0)
                {
                    RwUInt32 readType, readLength;

                    if (!_rwStreamReadChunkHeader(stream, &readType, &readLength, NULL, NULL))
                    {
                        return NULL;
                    }

                    entry = reg->firstRegEntry;
                    while (entry)
                    {
                        if (entry->pluginID == readType)
                        {
                            break;
                        }

                        entry = entry->nextRegEntry;
                    }

                    if (entry && entry->readCB)
                    {
                        if (!entry->readCB(stream, readLength, object, entry->offset, entry->size))
                        {
                            return NULL;
                        }
                    }
                    else
                    {
                        if (!RwStreamSkip(stream, readLength))
                        {
                            return NULL;
                        }
                    }

                    length -= readLength + rwCHUNKHEADERSIZE;
                }

                entry = reg->firstRegEntry;
                while (entry)
                {
                    if (entry->alwaysCB)
                    {
                        if (!entry->alwaysCB(object, entry->offset, entry->size))
                        {
                            return NULL;
                        }
                    }

                    entry = entry->nextRegEntry;
                }
            }

            return reg;
        }

        RWERROR((E_RW_BADVERSION));
        return NULL;
    }

    ChunkError = 1;

    return NULL;
}

const RwPluginRegistry *_rwPluginRegistryInvokeRights(const RwPluginRegistry *reg, RwUInt32 id, void *obj,
                                                      RwUInt32 extraData)
{
    RwPluginRegEntry *entry = reg->firstRegEntry;

    while (entry)
    {
        if (entry->pluginID == id)
        {
            if (entry->rightsCB)
            {
                if (!entry->rightsCB(obj, entry->offset, entry->size, extraData))
                {
                    return NULL;
                }

                return reg;
            }

            return NULL;
        }

        entry = entry->nextRegEntry;
    }

    return NULL;
}

RwInt32 _rwPluginRegistryGetSize(const RwPluginRegistry *reg, const void *object)
{
    RwInt32 size = 0;
    RwPluginRegEntry *entry = reg->firstRegEntry;

    while (entry)
    {
        if (entry->getSizeCB)
        {
            RwInt32 thisSize = entry->getSizeCB(object, entry->offset, entry->size);

            if (thisSize > 0)
            {
                size += thisSize + rwCHUNKHEADERSIZE;
            }
        }

        entry = entry->nextRegEntry;
    }

    return size;
}

const RwPluginRegistry *_rwPluginRegistryWriteDataChunks(const RwPluginRegistry *reg, RwStream *stream,
                                                         const void *object)
{
    RwPluginRegEntry *entry;

    if (!RwStreamWriteChunkHeader(stream, rwID_EXTENSION, _rwPluginRegistryGetSize(reg, object)))
    {
        return NULL;
    }

    entry = reg->firstRegEntry;
    while (entry)
    {
        if (entry->getSizeCB && entry->writeCB)
        {
            RwInt32 size = entry->getSizeCB(object, entry->offset, entry->size);

            if (size > 0)
            {
                if (!RwStreamWriteChunkHeader(stream, entry->pluginID, size))
                {
                    return NULL;
                }

                if (!entry->writeCB(stream, size, object, entry->offset, entry->size))
                {
                    return NULL;
                }
            }
        }

        entry = entry->nextRegEntry;
    }

    return reg;
}

const RwPluginRegistry *_rwPluginRegistrySkipDataChunks(const RwPluginRegistry *reg, RwStream *stream)
{
    RwUInt32 length;

    if (!RwStreamFindChunk(stream, rwID_EXTENSION, &length, NULL))
    {
        return NULL;
    }

    while (length > 0)
    {
        RwUInt32 readLength;

        if (!_rwStreamReadChunkHeader(stream, NULL, &readLength, NULL, NULL))
        {
            return NULL;
        }

        if (!RwStreamSkip(stream, readLength))
        {
            return NULL;
        }

        length -= readLength + rwCHUNKHEADERSIZE;
    }

    return reg;
}
