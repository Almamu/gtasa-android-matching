// Not matching yet: 35 of 43 functions match (built with the src/ batexdb.h, RQTexture.h and RenderQueue.h).
// - TextureDatabaseRuntime::DeleteTextures: 8 bytes short. The line table puts `deleted += deletedAmt` (974) before
//   the S_Inactive store (975), which keeps the two status stores in separate blocks as in the original; what's
//   left is the loop: the original checks `toDelete && deletionQueue.n()` in one if-converted entry block and
//   duplicates the n() check into both latches, ours keeps n() in a header block the S_Inactive latch jumps back to
//   (tried int deleted, a break on !n(), Remove(numEntries - 1), a continue in the if).
// - TextureDatabaseRuntime::UpdateStreaming: 180 bytes long; clang inlines DeleteTextures into it, the original
//   calls it (it does inline it into the destructor). Probably follows from the DeleteTextures difference.
// - ~TextureDatabaseRuntime (D1/D2): 8 bytes short, inlines DeleteTextures (the same difference).
// - TextureDatabaseRuntime::SortEntries: 68 bytes short; register allocation from the prologue, and
//   newDataOffsets.AddZeroed's realloc laid out in line where the original puts it after the copies.
// - TextureDatabaseRuntime::LoadFullTexture: same size; this and entryIndex swap sb/sl.
// - TextureDatabaseRuntime::Load: 8 bytes long, from its first instructions.
// - TextureListingContainer::CreateRaster: 4 bytes long; the original keeps the raster in r5 and spills less (its
//   frame is 0xc against our 0x14); the mip loop is rotated differently.
#include "batexdb.h"
#include "../../../../Code/FrontEnd/loadingscreen.h"
#include "../../../../OSWrapper/OS_BASE/OS/OSTime.h"
#include "../../driver/mbr/baintogl.h"
#include "../../rq/RenderQueue.h"
#include "../../tool/png/rtpng.h"
#include "../baimras.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// defined in Main.cpp
extern "C" bool pumpHack;
// defined in MobileMenu.cpp
bool UseHiDetailPlayer();

void StartTexdbThread()
{
}

void StopTexdbThread()
{
}

inline int GetTexelsPerSecond()
{
    if (RQHasCap(RQC_SlowGPU))
        return 225280;

    if (RQHasCap(RQC_IsMali))
        return 768000;

    return 512000;
}

bool IsLowSpecDevice()
{
    return false;
}

int GetMaxStorage()
{
    return 0x2D00000;
}

void CheckForPump()
{
    static unsigned int lastPump = OS_TimeMS();
    int currentTime = OS_TimeMS();

    if (currentTime - lastPump > 33)
    {
        CLoadingScreen::Pump();
        lastPump = currentTime;
    }
}

TDBArray<TextureDatabaseRuntime *> TextureDatabaseRuntime::registered;
TDBArray<TextureDatabaseRuntime *> TextureDatabaseRuntime::loaded;
unsigned int TextureDatabaseRuntime::storedTexels;
char TextureDatabaseRuntime::curParentName[64];
TDBArray<RwTexture *> TextureDatabaseRuntime::detailTextures;
bool TextureDatabaseRuntime::isWriteMode;

RwRaster *TextureListingContainer::CreateRaster(const TextureDatabaseEntry &forEntry) const
{
    unsigned int flags = rwRASTERTYPETEXTURE | rwRASTERFORMAT888;

    if (forEntry.format == F_RUNTIME)
        flags = rwRASTERTYPETEXTURE | rwRASTERFORMAT8888;

    if (forEntry.alphaFormat != AF_None)
        flags = rwRASTERTYPETEXTURE | rwRASTERFORMAT8888;

    if (forEntry.flags & 1)
        flags |= rwRASTERFORMATMIPMAP;

    RwRaster *raster = RwRasterCreate(forEntry.width, forEntry.height, 32, flags);
    _rwGlRasterExt *rasExt = RASTEREXTFROMRASTER(raster);

    rasExt->dxtFormat = forEntry.alphaFormat != AF_None ? 5 : 1;
    rasExt->cube = 0;
    rasExt->alpha = forEntry.alphaFormat != AF_None;

    RQTextureFormat destFormat = listing.GetRQFormat();
    const RwUInt32 numMips = listing.GetMipCount();

    rasExt->tex = RQTexture::Create(destFormat, listing.width, listing.height, numMips > 1);

    if (RQIsPowerOf2(listing.width) && RQIsPowerOf2(listing.height))
        rasExt->tex->SetWrap(WM_Repeat, WM_Repeat);
    else
        rasExt->tex->SetWrap(WM_Clamp, WM_Clamp);

    RwUInt32 curWidth;
    RwUInt32 curHeight;
    RwUInt32 curMip;
    RwUInt8 *curData = (RwUInt8 *)data;

    if (forEntry.format == F_RUNTIME)
    {
        raster->cpPixels = (RwUInt8 *)malloc(listing.width * listing.height * 4);
        raster->privateFlags |= 0x100;
        RQTexture::ConvertToRaw32(raster->cpPixels, (unsigned char *)data, listing.width, listing.height, destFormat);
    }

    for (curMip = 0; curMip < numMips; curMip++)
    {
        int mipSize = listing.GetMipSize(curMip);

        rasExt->tex->UploadMip(curMip, curData);

        if (mipSize > listing.GetMipSize(curMip + 1))
            curData += listing.GetMipSize(curMip);
    }

    rasExt->tex->SetMipMode(numMips == 1 ? MM_None : MM_LinearLinear);
    raster->dbEntry = (TextureDatabaseEntry *)&forEntry;

    return raster;
}

RwTexture *TextureDatabaseEntry::LoadInstance(const TextureListingContainer &container)
{
    RwRaster *raster = container.CreateRaster(*this);

    if (instance)
    {
        RwRasterDestroy(instance->raster);
        instance->raster = NULL;
        RwTextureSetRaster(instance, raster);
    }
    else
    {
        instance = RwTextureCreate(raster);
        RwTextureSetName(instance, name);
    }

    if (HasMipBias())
    {
        raster->privateFlags |= 0x80;

        _rwGlRasterExt *rasExt = RASTEREXTFROMRASTER(raster);
        rasExt->tex->SetAniso(AM_High);
    }

    if (HasDetailTexture())
        raster->privateFlags |= 0x40;

    if (flags & 0x40)
        raster->privateFlags |= 0x20;

    if (flags & 0x80)
        raster->privateFlags |= 0x10;

    if (flags & 0x100)
        raster->privateFlags |= 0x200;

    if (flags & 0x200)
        raster->privateFlags |= 0x400;

    return instance;
}

RwTexture *TextureDatabaseEntry::LoadPNG(const char *filename)
{
    RwImage *pImage = RtPNGImageRead(filename);
    int w, h, d, f;

    RwImageFindRasterFormat(pImage, rwRASTERTYPETEXTURE, &w, &h, &d, &f);

    RwRaster *raster = RwRasterCreate(w, h, d, f);

    RwRasterSetFromImage(raster, pImage);
    raster->dbEntry = this;

    if (instance)
    {
        RwRasterDestroy(instance->raster);
        instance->raster = NULL;
        RwTextureSetRaster(instance, raster);
    }
    else
    {
        instance = RwTextureCreate(raster);
        RwTextureSetName(instance, name);
    }

    RwImageDestroy(pImage);

    return instance;
}

unsigned int TextureDatabaseEntry::Delete()
{
    if (instance->refCount == 1)
    {
        _rwGlRasterExt *ext = RASTEREXTFROMRASTER(instance->raster);
        unsigned int amt = ext->tex->GetWidth() * ext->tex->GetHeight();

        instance->refCount = 0;
        TextureAnnihilate(instance);
        instance = NULL;

        return amt;
    }

    return 0;
}

int TextureDatabaseRuntime::GetEntry(const char *name, bool &hasSibling)
{
    unsigned int nameHash = HashString(name);
    unsigned int hashEntry = nameHash % numHashes;
    unsigned int startSearch = hashOffsets[hashEntry];
    unsigned int endSearch = hashOffsets[hashEntry + 1];

    for (unsigned int i = startSearch; i < endSearch; i++)
    {
        if (entries[i].nameHash == nameHash)
        {
            hasSibling |= entries[i].HasSiblings();

            if (entries[i].IsAffiliate())
                return GetEntry(entries[i].matchingName, hasSibling);

            return i;
        }
    }

    return -1;
}

RwTexture *TextureDatabaseRuntime::GetRWTexture(int entryNum)
{
    if (entryNum == -1)
        return NULL;

    {
        TextureDatabaseEntry &entry = entries[entryNum];

        if (entry.GetInstance())
        {
            if (entry.status == S_Stopped)
                StreamFullTexture(entryNum);
            else if (entry.status == S_LoadedCanDelete)
                CancelDeletion(entryNum);
        }
        else if (entry.streamMode == SM_Immediate)
        {
            storedTexels += LoadFullTexture(entryNum);
        }
        else
        {
            entry.LoadInstance(thumbs[loadedFormat][entryNum]);
            StreamFullTexture(entryNum);
        }

        return entry.GetInstance();
    }
}

unsigned int TextureDatabaseRuntime::LoadFullTexture(unsigned int entryIndex)
{
    _rwGlRasterExt *rasExt;

    if (loadedFormat != DF_UNC)
    {
        TextureListingContainer cont;

        OS_FileSetPosition(streamFile, fullDataOffsets[entryIndex]);
        OS_FileRead(streamFile, &cont.listing, 8);

        cont.dataSize = cont.listing.GetTotalSize();
        cont.ownsData = true;

        unsigned int size = 0;
        unsigned int rleToken = 0;

        OS_FileRead(streamFile, &size, 4);
        OS_FileRead(streamFile, &rleToken, 4);

        if (rleToken)
        {
            void *srcData = malloc(size - 4);

            OS_FileRead(streamFile, srcData, size - 4);

            const unsigned int segSize = cont.listing.GetRLESegSize();
            const unsigned int toMalloc = (cont.dataSize + segSize - 1) & -segSize;
            int mallocSize = (toMalloc + 3) & ~3;

            cont.data = malloc(mallocSize);
            memset(cont.data, 0, mallocSize);

            RLEDecompress((unsigned char *)cont.data, cont.dataSize, (const unsigned char *)srcData,
                          cont.listing.GetRLESegSize(), rleToken);
            free(srcData);
        }
        else
        {
            int mallocSize = (cont.dataSize + 3) & ~3;

            cont.data = malloc(mallocSize);
            memset(cont.data, 0, mallocSize);
            OS_FileRead(streamFile, cont.data, cont.dataSize);
        }

        if (cont.listing.hasMipChain && RQHasCap(RQC_LowMemory) && cont.listing.width > 4 &&
            categories[entries[entryIndex].category].onFootPriority != 10 && entries[entryIndex].format != F_RUNTIME)
        {
            TextureListingContainer droppedMip = cont;

            droppedMip.ownsData = false;
            droppedMip.listing.width = cont.listing.width / 2;
            droppedMip.listing.height = cont.listing.height / 2;

            unsigned int newSize = droppedMip.listing.GetTotalSize();

            droppedMip.dataSize = newSize;
            droppedMip.data = (RwUInt8 *)droppedMip.data + cont.dataSize - newSize;

            entries[entryIndex].LoadInstance(droppedMip);
        }
        else
        {
            entries[entryIndex].LoadInstance(cont);
        }
    }
    else
    {
        char buff[256];

        GetPNGFilename(buff, entries[entryIndex].name);
        entries[entryIndex].LoadPNG(buff);
    }

    entries[entryIndex].status = S_FullyLoaded;
    rasExt = RASTEREXTFROMRASTER(entries[entryIndex].instance->raster);

    return rasExt->tex->GetWidth() * rasExt->tex->GetHeight();
}

void TextureDatabaseRuntime::FullyLoad()
{
    for (unsigned int i = 0; i < entries.n(); i++)
    {
        if (entries[i].IsAffiliate())
            continue;

        if (entries[i].status != S_FullyLoaded)
            storedTexels += LoadFullTexture(i);

        entries[i].instance->refCount++;
    }
}

void TextureDatabaseRuntime::StreamFullTexture(unsigned int entryIndex)
{
    if (entries[entryIndex].streamMode == SM_PriorityStreamed)
    {
        priorityStreamingQueue.Insert(entryIndex, 0);
        entries[entryIndex].status = S_StreamingIn;
    }
    else
    {
        unrenderedStreamingQueue.Add(entryIndex);
        entries[entryIndex].status = S_StreamingInUnrendered;
    }
}

void TextureDatabaseRuntime::UpdateStreaming(float deltaTime, bool flush)
{
    static int texelOverrun;
    int texelsToStream = texelOverrun + (int)(GetTexelsPerSecond() * deltaTime);

    if (storedTexels > GetMaxStorage() || flush)
    {
        int desiredAmt = storedTexels - GetMaxStorage();

        if (texelsToStream > 0)
            desiredAmt += texelsToStream * 2;

        for (int i = loaded.n() - 1; i >= 0 && (desiredAmt > 0 || flush); i--)
        {
            unsigned int deleted = loaded[i]->DeleteTextures(flush ? GetMaxStorage() : desiredAmt);

            desiredAmt -= deleted;
            storedTexels -= deleted;
        }
    }

    if (!loaded.n())
        return;

    for (unsigned int priority = 0; priority < 3; priority++)
    {
        for (int i = loaded.n() - 1; i >= 0 && (texelsToStream > 0 || flush); i--)
        {
            unsigned int streamed =
                loaded[i]->UpdateTextureStreaming(flush ? GetMaxStorage() : texelsToStream, priority);

            texelsToStream -= streamed;
            storedTexels += streamed;
        }
    }

    for (unsigned int i = 0; i < loaded.n(); i++)
        loaded[i]->MarkTexturesAsUnrendered();

    if (texelsToStream < 0 && !flush)
        texelOverrun = texelsToStream;
}

static TDBArray<unsigned int> *compareArray;

int textureCompare(const void *a, const void *b)
{
    return (*compareArray)[*(const unsigned int *)a] < (*compareArray)[*(const unsigned int *)b] ? -1 : 1;
}

unsigned int TextureDatabaseRuntime::UpdateTextureStreaming(unsigned int toStream, unsigned int priorityClass)
{
    unsigned int texelCount = 0;
    TDBArray<unsigned int> *workArray;

    switch (priorityClass)
    {
    case 0:
        workArray = &priorityStreamingQueue;
        break;
    case 1:
        workArray = &renderedStreamingQueue;
        break;
    case 2:
        workArray = &unrenderedStreamingQueue;
        break;
    default:
        workArray = NULL;
        break;
    }

    bool flushing = toStream == GetMaxStorage();
    unsigned int startTime = OS_TimeMS();

    while (workArray->n())
    {
        unsigned int index;

        if (priorityClass == 2)
        {
            index = workArray->Last();
            workArray->Remove(workArray->n() - 1);
        }
        else
        {
            index = (*workArray)[0];
            workArray->Remove(0);
        }

        texelCount += LoadFullTexture(index);

        if (!flushing && texelCount > toStream)
            break;

        CheckForPump();
    }

    return texelCount;
}

unsigned int TextureDatabaseRuntime::DeleteTextures(unsigned int toDelete)
{
    unsigned int deleted = 0;

    while (deleted < toDelete && deletionQueue.n())
    {
        unsigned int index = deletionQueue.Last();

        deletionQueue.Remove(deletionQueue.n() - 1);

        unsigned int deletedAmt = entries[index].Delete();

        if (deletedAmt)
        {
            deleted += deletedAmt;
            entries[index].status = S_Inactive;
        }
        else
        {
            entries[index].status = S_FullyLoaded;
        }
    }

    return deleted;
}

void TextureDatabaseRuntime::MarkTexturesAsUnrendered()
{
    if (!renderedStreamingQueue.n())
        return;

    for (unsigned int i = 0; i < renderedStreamingQueue.n(); i++)
        entries[renderedStreamingQueue[i]].status = S_StreamingInUnrendered;

    unrenderedStreamingQueue.AddArray(&renderedStreamingQueue[0], renderedStreamingQueue.n());
    renderedStreamingQueue.Clear();
}

void TextureDatabaseRuntime::SetAsRendered(unsigned int index)
{
    int found = unrenderedStreamingQueue.Find(index);

    if (found >= 0)
        unrenderedStreamingQueue.RemoveUnordered(found);

    renderedStreamingQueue.Add(index);
}

void TextureDatabaseRuntime::StopStreaming(unsigned int index)
{
    unrenderedStreamingQueue.RemoveItemUnordered(index);
    renderedStreamingQueue.RemoveItemUnordered(index);
    priorityStreamingQueue.RemoveItemUnordered(index);
}

void TextureDatabaseRuntime::QueueForDeletion(unsigned int index)
{
    deletionQueue.Add(index);
}

void TextureDatabaseRuntime::CancelDeletion(unsigned int index)
{
    deletionQueue.RemoveItemUnordered(index);
}

void TextureDatabaseRuntime::Register(TextureDatabaseRuntime *toRegister)
{
    if (!IsRegistered(toRegister))
        registered.Add(toRegister);
}

void TextureDatabaseRuntime::Unregister(TextureDatabaseRuntime *toUnregister)
{
    int index = registered.Find(toUnregister);

    if (index != -1)
        registered.Remove(index);
}

RwTexture *TextureDatabaseRuntime::GetTexture(const char *name)
{
    if (!registered.n())
        return NULL;

    bool dumpTextures = false;

    {
        bool hasSibling = false;
        int foundIndex = -1;
        int foundDatabase = -1;

        for (unsigned int i = 0; i < registered.n(); i++)
        {
            int entryNum = registered[i]->GetEntry(name, hasSibling);

            if (entryNum != -1)
            {
                foundIndex = entryNum;
                foundDatabase = i;
            }
        }

        if (hasSibling && curParentName[0])
        {
            char parentedName[128];

            snprintf(parentedName, 128, "%s_%s", name, curParentName);

            for (unsigned int i = 0; i < registered.n(); i++)
            {
                int entryNum = registered[i]->GetEntry(parentedName, hasSibling);

                if (entryNum != -1)
                {
                    foundIndex = entryNum;
                    foundDatabase = i;
                }
            }
        }

        if (foundDatabase == -1)
            return NULL;

        return registered[foundDatabase]->GetRWTexture(foundIndex);
    }
}

TextureDatabaseRuntime *TextureDatabaseRuntime::GetDatabaseFor(TextureDatabaseEntry *entry, unsigned int *intoIndex)
{
    for (unsigned int i = 0; i < loaded.n(); i++)
    {
        int index = loaded[i]->GetEntryIndex(entry);

        if (index != -1)
        {
            if (intoIndex)
                *intoIndex = index;

            return loaded[i];
        }
    }

    return NULL;
}

void TextureDatabaseRuntime::RenderingTextureEntry(TextureDatabaseEntry *entry)
{
    if (pumpHack)
        return;

    unsigned int index;
    TextureDatabaseRuntime *db = GetDatabaseFor(entry, &index);

    if (entry->status == S_StreamingInUnrendered)
    {
        entry->status = S_StreamingIn;
        db->SetAsRendered(index);
    }
}

void TextureDatabaseRuntime::CanUnloadTextureEntry(TextureDatabaseEntry *entry)
{
    unsigned int index;
    TextureDatabaseRuntime *db = GetDatabaseFor(entry, &index);

    if (entry->status == S_StreamingInUnrendered || entry->status == S_StreamingIn)
    {
        entry->status = S_Stopped;
        db->StopStreaming(index);
    }
    else if (entry->status == S_FullyLoaded)
    {
        entry->status = S_LoadedCanDelete;
        db->QueueForDeletion(index);
    }
}

void TextureDatabaseRuntime::SetWriteMode(bool withValue)
{
    isWriteMode = withValue;
}

struct EntryIndex
{
    unsigned int index;
    int hash;

    static int sort(const void *a, const void *b)
    {
        return ((const EntryIndex *)a)->hash - ((const EntryIndex *)b)->hash;
    }
};

void TextureDatabaseRuntime::SortEntries(bool justEntries)
{
    numHashes = 1;

    unsigned int sizeCrawl = entries.n() >> 4;

    while (sizeCrawl)
    {
        numHashes <<= 1;
        sizeCrawl >>= 1;
    }

    if (numHashes < 8)
        numHashes = 8;

    TDBArray<EntryIndex> sortedArray(entries.n());
    sortedArray.AddZeroed(entries.n());

    for (unsigned int i = 0; i < entries.n(); i++)
    {
        sortedArray[i].index = i;
        sortedArray[i].hash = entries[i].nameHash % numHashes;
    }

    qsort(&sortedArray[0], sortedArray.n(), sizeof(EntryIndex), EntryIndex::sort);

    TDBArray<TextureDatabaseEntry> newEntries(entries.n());
    TDBArray<TextureListingContainer> newThumbs(entries.n());
    TDBArray<unsigned int> newDataOffsets(entries.n());

    newEntries.AddZeroed(entries.n());
    newThumbs.AddZeroed(entries.n());
    newDataOffsets.AddZeroed(entries.n());

    for (unsigned int i = 0; i < sortedArray.n(); i++)
    {
        newEntries[i] = entries[sortedArray[i].index];

        if (!justEntries)
        {
            newThumbs[i] = thumbs[loadedFormat][sortedArray[i].index];
            newDataOffsets[i] = fullDataOffsets[sortedArray[i].index];
        }
    }

    memcpy(&entries[0], &newEntries[0], entries.n() * sizeof(TextureDatabaseEntry));

    if (!justEntries)
    {
        memcpy(&thumbs[loadedFormat][0], &newThumbs[0], entries.n() * sizeof(TextureListingContainer));
        memcpy(&fullDataOffsets[0], &newDataOffsets[0], entries.n() * sizeof(unsigned int));
    }

    hashOffsets.Clear();
    hashOffsets.Reserve(numHashes + 1);

    for (unsigned int i = 0; i <= numHashes; i++)
        hashOffsets.Add(entries.n());

    for (unsigned int i = 0; i < entries.n(); i++)
    {
        unsigned int hash = entries[i].nameHash % numHashes;

        if (hashOffsets[hash] > i)
            hashOffsets[hash] = i;
    }

    entries.Shrink();
    hashOffsets.Shrink();

    if (!justEntries)
    {
        thumbs[loadedFormat].Shrink();
        fullDataOffsets.Shrink();
    }

    for (unsigned int i = 0; i < newThumbs.n(); i++)
    {
        newThumbs[i].data = NULL;
        newThumbs[i].ownsData = false;
    }
}

void TextureDatabaseRuntime::ReloadEntries()
{
    categories.Clear();

    TDBArray<TextureDatabaseEntry> oldEntries(entries.n());

    oldEntries.AddZeroed(entries.n());
    memcpy(&oldEntries[0], &entries[0], entries.n() * sizeof(TextureDatabaseEntry));
    entries.Clear();

    if (LoadEntries(true, false))
    {
        SortEntries(true);

        for (unsigned int i = 0; i < entries.n(); i++)
        {
            if (entries[i].nameHash != oldEntries[i].nameHash)
                return;
        }

        for (unsigned int i = 0; i < oldEntries.n(); i++)
        {
            entries[i].instance = oldEntries[i].instance;
            entries[i].status = oldEntries[i].status;

            if (!entries[i].IsAffiliate() && entries[i].instance)
            {
                RwRaster *inst = entries[i].instance->raster;

                inst->privateFlags &= ~0x6F0;

                if (entries[i].HasMipBias())
                    inst->privateFlags |= 0x80;

                if (entries[i].HasDetailTexture())
                    inst->privateFlags |= 0x40;

                if (entries[i].flags & 0x40)
                    inst->privateFlags |= 0x20;

                if (entries[i].flags & 0x80)
                    inst->privateFlags |= 0x10;

                if (entries[i].flags & 0x100)
                    inst->privateFlags |= 0x200;

                if (entries[i].flags & 0x200)
                    inst->privateFlags |= 0x400;
            }
        }
    }
}

TextureDatabaseRuntime::~TextureDatabaseRuntime()
{
    if (streamFile)
    {
        OS_FileClose(streamFile);
        streamFile = NULL;
    }

    for (unsigned int i = 0; i < entries.n(); i++)
    {
        if (entries[i].IsDetailTexture())
        {
            RwTextureDestroy(detailTextures[entries[i].IsDetailTexture() - 1]);
            detailTextures[entries[i].IsDetailTexture() - 1] = NULL;
        }
    }

    DeleteTextures(GetMaxStorage());

    {
        int index = loaded.Find(this);

        if (index != -1)
            loaded.Remove(index);
    }
}

TextureDatabaseRuntime *TextureDatabaseRuntime::Load(const char *withName, bool fullyLoad,
                                                     TextureDatabaseFormat forcedFormat)
{
    for (unsigned int i = 0; i < loaded.n(); i++)
    {
        if (!strcmp(loaded[i]->GetName(), withName))
            return loaded[i];
    }

    TextureDatabaseRuntime *loadedDB = new TextureDatabaseRuntime(withName);

    if (forcedFormat == DF_Default)
    {
        if (RQHasCap(RQC_PVR))
            forcedFormat = DF_PVR;
        else if (RQHasCap(RQC_DXT) || RQHasCap(RQC_ATC))
            forcedFormat = DF_DXT;
        else
            forcedFormat = DF_ETC;
    }

    loadedDB->loadedFormat = forcedFormat;

    if (!loadedDB->LoadEntries(true, false))
        return NULL;

    {
        bool ret = loadedDB->LoadThumbs(loadedDB->loadedFormat, true);

        if (ret)
            loadedDB->LoadDataOffsets(loadedDB->loadedFormat, loadedDB->fullDataOffsets, loadedDB->streamFile, false);
    }

    loadedDB->SortEntries(false);

    for (unsigned int i = 0; i < loadedDB->entries.n(); i++)
    {
        unsigned int detailIndex = loadedDB->entries[i].IsDetailTexture();

        if (detailIndex)
        {
            if (detailIndex - 1 >= detailTextures.n())
                detailTextures.AddZeroed(detailIndex - detailTextures.n());

            detailTextures[detailIndex - 1] = loadedDB->GetRWTexture(i);
            detailTextures[detailIndex - 1]->refCount++;
        }
    }

    loaded.Add(loadedDB);

    if (fullyLoad)
        loadedDB->FullyLoad();

    return loadedDB;
}

void TextureDatabaseRuntime::Unload()
{
    for (unsigned int i = 0; i < entries.n(); i++)
    {
        if (!entries[i].IsAffiliate() && entries[i].instance)
            RwTextureDestroy(entries[i].instance);
    }
}

TextureDatabaseRuntime *TextureDatabaseRuntime::GetDatabase(const char *withName)
{
    if (!strcmp(withName, "player") && UseHiDetailPlayer())
        return GetDatabase("playerhi");

    for (unsigned int i = 0; i < loaded.n(); i++)
    {
        if (!strcmp(loaded[i]->GetName(), withName))
            return loaded[i];
    }

    return NULL;
}

void TextureDatabaseRuntime::ListOverrun()
{
    bool sibling;

    for (unsigned int i = 0; i < registered.n(); i++)
    {
        for (unsigned int tex = 0; tex < registered[i]->entries.n(); tex++)
        {
            TextureDatabaseEntry &entry = registered[i]->entries[tex];

            for (unsigned int j = i + 1; j < registered.n(); j++)
                registered[j]->GetEntry(entry.name, sibling);
        }
    }
}
