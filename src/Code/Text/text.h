// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CKeyEntry
{
public:
    GxtChar *pData;
    UInt32 TextHashKey;
};

class CKeyArray
{
public:
    CKeyEntry *pBuffer;
    UInt32 Count;
};

class CData
{
public:
    GxtChar *pBuffer;
    Int32 Count;
};

struct MissionTextOffset
{
    char KeyStem[8];
    UInt32 Offset;
};

class CMissionTextOffsets
{
public:
    MissionTextOffset OffsetEntries[200];
    UInt16 NumberOfEntries;
};

class CText
{
    CKeyArray KeyArray;
    CData Data;
    CKeyArray MissionTextKeyArray;
    CData MissionTextData;
    Char LanguageCode;
    Bool8 bUsesMultipleTextChunks;
    Bool8 bTextIsLoaded;
    Bool8 bMissionTextIsLoaded;
    Char LoadedMissionTextName[8];
    Char LoadedCDErrorText[255];
    CMissionTextOffsets MissionTextOffsets;
public:
    GxtChar *Get(const char *Ident);
    void Load(bool8 bKeepMissionText);
    void LoadMissionText(char *pMissionTextStem);
    void Unload(bool8 bKeepMissionText);
};

// defined in text.cpp
extern CText TheText;
extern "C" GxtChar gGxtString[550];
extern "C" GxtChar gGxtString2[550];
Char *GxtCharToAscii(GxtChar *pInString, UInt8 amount_to_shift);
