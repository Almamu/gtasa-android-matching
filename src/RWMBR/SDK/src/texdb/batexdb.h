// Partial: declarations are added as decompiled units need them.
#pragma once

#include <stdlib.h>
#include <string.h>
#include "../../../../OSWrapper/OS_BASE/OS/OSFile.h"
#include "../../rq/RQTexture.h"
#include "../baimage.h"
#include "../baraster.h"
#include "../batextur.h"

struct TextureCategory;
struct TextureDatabase;
struct TextureDatabaseEntry;
struct TextureDatabaseRuntime;
struct TextureListingContainer;

enum TDBFormat
{
    F_PNG,
    F_U32,
    F_CMPHIGH,
    F_CMPMED,
    F_CMPLOW,
    F_L8,
    F_LA16,
    F_RUNTIME,
    F_U565,
};

enum TDBAlphaFormat
{
    AF_None,
    AF_OneBit,
    AF_Full,
};

enum TDBStreamingMode
{
    SM_Streamed,
    SM_Immediate,
    SM_PriorityStreamed,
};

enum TDBStatus
{
    S_Inactive,
    S_StreamingInUnrendered,
    S_StreamingIn,
    S_FullyLoaded,
    S_Stopped,
    S_LoadedCanDelete,
};

enum TextureDatabaseFormat
{
    DF_UNC,
    DF_DXT,
    DF_360,
    DF_PS3,
    DF_PVR,
    DF_ETC,
    DF_Default,
    DF_ALL,
};

template <typename T>
struct TDBArray
{
    unsigned int numAlloced;  // 0x0
    unsigned int numEntries;  // 0x4
    T *dataPtr;  // 0x8

    ~TDBArray() { Dealloc(); }

    unsigned int Add(const T &Item)
    {
        if (numAlloced < numEntries + 1)
            Realloc(numEntries + 1, true);

        dataPtr[numEntries] = Item;
        numEntries++;

        return numEntries - 1;
    }

    unsigned int AddZeroed(unsigned int numToAdd)
    {
        if (numAlloced < numEntries + numToAdd)
            Realloc(numEntries + numToAdd, true);

        memset(&dataPtr[numEntries], 0, numToAdd * sizeof(T));
        numEntries += numToAdd;

        return numEntries - numToAdd;
    }

    void Clear()
    {
        for (unsigned int i = 0; i < numEntries; i++)
            dataPtr[i].~T();

        numEntries = 0;
    }

    void Dealloc()
    {
        Clear();

        if (dataPtr)
        {
            free(dataPtr);
            dataPtr = NULL;
        }

        numAlloced = 0;
    }

    int Find(const T &Item)
    {
        for (unsigned int i = 0; i < numEntries; i++)
        {
            if (dataPtr[i] == Item)
                return i;
        }

        return -1;
    }

    unsigned int n() const { return numEntries; }
    T &operator[](unsigned int index) { return dataPtr[index]; }

    void Shrink() { Realloc(numEntries, false); }

protected:
    void Realloc(unsigned int minSize, bool expand)
    {
        unsigned int newSize = expand ? minSize * 3 / 2 + 3 : minSize;

        if (newSize != numAlloced)
        {
            unsigned int mallocSize = newSize * sizeof(T);
            T *newPtr = (T *)malloc(mallocSize);

            if (dataPtr)
            {
                memmove(newPtr, dataPtr, numEntries * sizeof(T));
                free(dataPtr);
            }

            numAlloced = newSize;
            dataPtr = newPtr;
        }
    }
};

struct TextureListing
{
    unsigned short nameHash;  // 0x0
    unsigned short format;  // 0x2
    unsigned short width;  // 0x4
    unsigned short height : 15;  // 0x6
    unsigned short hasMipChain : 1;  // 0x6

    unsigned int GetTotalSize() const;
    unsigned int GetMipCount() const;
    unsigned int GetMipSize(unsigned int mip) const;
    RQTextureFormat GetRQFormat() const;
    unsigned int GetRLESegSize() const;
};

#pragma pack(push, 1)
struct TextureListingContainer
{
    TextureListing listing;  // 0x0
    void *data;  // 0x8
    unsigned int dataSize;  // 0xc
    bool ownsData;  // 0x10

    ~TextureListingContainer();
    RwRaster *CreateRaster(const TextureDatabaseEntry &forEntry) const;
};
#pragma pack(pop)

// packed: the original copies it with __aeabi_memmove and never pairs its stores
#pragma pack(push, 1)
struct TextureCategory
{
    const char *name;  // 0x0
    unsigned int onFootPriority;  // 0x4
    unsigned int slowCarPriority;  // 0x8
    unsigned int fastCarPriority;  // 0xc
    unsigned short defaultFormat;  // 0x10
    unsigned short defaultStreamMode;  // 0x12
};
#pragma pack(pop)

// packed: the DWARF puts width at 0xf and the instance at 0x13
#pragma pack(push, 1)
struct TextureDatabaseEntry
{
    const char *name;
    unsigned int nameHash;
    unsigned short format : 4;
    unsigned short alphaFormat : 4;
    unsigned short streamMode : 4;
    unsigned short status : 4;
    unsigned short flags;
    unsigned char category;
    unsigned char detailTexture;
    unsigned char detailTiling;
    unsigned short width;
    unsigned short height;
    union
    {
        RwTexture *instance;
        const char *matchingName;
    };

    RwTexture *LoadInstance(const TextureListingContainer &container);
    RwTexture *LoadPNG(const char *filename);
    bool IsAffiliate() const { return (flags & 4) != 0; }
    bool operator==(const TextureDatabaseEntry &other) const;
};
#pragma pack(pop)

struct TextureDatabase
{
    const char *name;  // 0x4
    TDBArray<TextureCategory> categories;  // 0x8
    TDBArray<TextureDatabaseEntry> entries;  // 0x14
    TDBArray<TextureListingContainer> thumbs[6];  // 0x20
    TDBArray<void *> toFree;  // 0x68
    TextureDatabaseFormat loadedFormat;  // 0x74

    TextureDatabase(const char *);
    virtual ~TextureDatabase();  // vtable 0

    bool LoadDataOffsets(TextureDatabaseFormat forFormat, TDBArray<unsigned int> &offsets, OSFile &filePointer,
                         bool createTOC);
    void LoadEntry(char *line, bool hashName);
    bool LoadEntries(bool hashNames, bool fromBackup);
    bool LoadDataFile(const char *filename, TDBArray<TextureListingContainer> &intoArray);
    bool LoadThumbs(TextureDatabaseFormat forFormat, bool setEntries);
    void GetPNGFilename(char *pngBuffer, const char *entryName);
};

struct TextureDatabaseRuntime : public TextureDatabase
{
    static TDBArray<TextureDatabaseRuntime *> registered;
    static TDBArray<TextureDatabaseRuntime *> loaded;
    static char curParentName[64];
    TDBArray<unsigned int> priorityStreamingQueue;  // 0x78
    TDBArray<unsigned int> renderedStreamingQueue;  // 0x84
    TDBArray<unsigned int> unrenderedStreamingQueue;  // 0x90
    TDBArray<unsigned int> deletionQueue;  // 0x9c
    OSFile streamFile;  // 0xa8
    TDBArray<unsigned int> fullDataOffsets;  // 0xac
    TDBArray<unsigned int> hashOffsets;  // 0xb8
    unsigned int numHashes;  // 0xc4

    TextureDatabaseRuntime(const char *);
    virtual ~TextureDatabaseRuntime();  // vtable 0

    static TextureDatabaseRuntime *GetDatabase(const char *withName);
    static void UpdateStreaming(float deltaTime, bool flush);
    static void SetParentName(const char *with) { strcpy(curParentName, with); }
    static void Register(TextureDatabaseRuntime *toRegister);
    static void Unregister(TextureDatabaseRuntime *toUnregister);
    static bool IsRegistered(TextureDatabaseRuntime *toCheck) { return registered.Find(toCheck) != -1; }
    static RwTexture *GetTexture(const char *name);
    static void CanUnloadTextureEntry(TextureDatabaseEntry *entry);
};
