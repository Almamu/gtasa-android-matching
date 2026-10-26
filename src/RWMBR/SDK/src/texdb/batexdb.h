// Partial: declarations are added as decompiled units need them.
#pragma once

#include <string.h>
#include "../../../../OSWrapper/OS_BASE/OS/OSFile.h"
#include "../batextur.h"

struct TextureCategory;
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
};
#pragma pack(pop)
struct TextureListingContainer;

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
};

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
