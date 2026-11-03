#include "text.h"
#include "messages.h"
#include "../Core/Game.h"
#include "../Core/KeyGen.h"
#include "../Core/Timer.h"
#include "../Core/fileMgr.h"
#include "../FrontEnd/Frontend.h"
#include <stdio.h>
#include <string.h>

extern "C" char anytimeMissionScript[8];

CText TheText;
GxtChar gGxtString[550];
GxtChar gGxtString2[550];
GxtChar GxtErrorString[25];

static const GxtChar FrenchUpperCaseTable[128] = {
    128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149,
    150, 65,  65,  65,  65,  132, 133, 69,  69,  69,  69,  73,  73,  73,  73,  79,  79,  79,  79,  85,  85,  85,
    85,  173, 173, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193,
    194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215,
    216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237,
    238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

static const GxtChar UpperCaseTable[128] = {
    128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149,
    150, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148,
    149, 173, 173, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193,
    194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215,
    216, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237,
    238, 239, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

bool8 CKeyArray::Load(const UInt32 Bytes, u_native FileId, UInt32 *pNumCharsRead, bool8 LoadFromMemoryCard)
{
    Int32 C;
    Int32 SizeRead;
    Char CharacterFromFile;

    Count = Bytes / sizeof(CKeyEntry);

    pBuffer = new CKeyEntry[Count];

    CFileMgr::Read_old(FileId, (char *)pBuffer, Bytes);
    *pNumCharsRead += Bytes;

    return true;
}

void CKeyArray::Unload()
{
    if (pBuffer)
    {
        delete[] pBuffer;
        pBuffer = NULL;
    }

    Count = 0;
}

void CKeyArray::Update(GxtChar *pDataBuffer)
{
    UInt32 I;

    CKeyEntry *p = pBuffer;
    for (I = 0; I < Count; I++)
    {
        p[I].pData = (GxtChar *)((UInt32)p[I].pData + (UInt32)pDataBuffer);
    }
}

GxtChar *CKeyArray::Search(const Char *pSearchKey, Bool8 *bFoundTheText)
{
    UInt32 hash_key = CKeyGen::GetUppercaseKey(pSearchKey);
    CKeyEntry *pFound = BinarySearch(hash_key, pBuffer, 0, Count - 1);

    if (pFound == NULL)
    {
        *bFoundTheText = false;
        return NULL;
    }

    *bFoundTheText = true;
    return pFound->pData;
}

CKeyEntry *CKeyArray::BinarySearch(const UInt32 hash_key, CKeyEntry *pBuffer, Int16 StartIndex, Int16 EndIndex)
{
    UInt16 MiddleIndex;

    while (StartIndex <= EndIndex)
    {
        MiddleIndex = (StartIndex + EndIndex) / 2;

        if (pBuffer[MiddleIndex].TextHashKey == hash_key)
        {
            return &pBuffer[MiddleIndex];
        }
        else if (hash_key <= pBuffer[MiddleIndex].TextHashKey)
        {
            EndIndex = MiddleIndex - 1;
        }
        else
        {
            StartIndex = MiddleIndex + 1;
        }
    }

    return NULL;
}

bool8 CData::Load(const UInt32 Bytes, u_native FileId, UInt32 *pNumCharsRead, bool8 LoadFromMemoryCard)
{
    Int32 C;
    Int32 SizeRead;
    Char CharacterFromFile;

    Count = Bytes / sizeof(GxtChar);

    pBuffer = new GxtChar[Count];

    CFileMgr::Read_old(FileId, (char *)pBuffer, Bytes);
    *pNumCharsRead += Bytes;

    return true;
}

void CData::Unload()
{
    if (pBuffer)
    {
        delete[] pBuffer;
        pBuffer = NULL;
    }

    Count = 0;
}

void CMissionTextOffsets::Load(const UInt32 Bytes, u_native FileId, UInt32 *pNumCharsRead, int32 ActualFileSize)
{
    UInt32 NumOfEntries = Bytes / sizeof(MissionTextOffset);

    CFileMgr::Read_old(FileId, (char *)OffsetEntries, NumOfEntries * sizeof(MissionTextOffset));
    *pNumCharsRead += NumOfEntries * sizeof(MissionTextOffset);

    for (UInt16 loop = 0; loop < NumOfEntries; loop++)
    {
    }

    NumberOfEntries = NumOfEntries;
}

GxtChar CText::GetUpperCase(const GxtChar C)
{
    switch (LanguageCode)
    {
    case 'e':
        if (C >= 'a' && C <= 'z')
            return C - 32;
        break;
    case 'f':
        if (C >= 'a' && C <= 'z')
            return C - 32;
        if (C >= 128 && C <= 255)
            return FrenchUpperCaseTable[C - 128];
        break;
    case 'g':
    case 'i':
    case 's':
        if (C >= 'a' && C <= 'z')
            return C - 32;
        if (C >= 128 && C <= 255)
            return UpperCaseTable[C - 128];
        break;
    }

    return C;
}

Char *GxtCharToAscii(GxtChar *pInString, UInt8 amount_to_shift)
{
    GxtChar *pU = pInString;
    static Char aStr[256];
    Int32 I = 0;

    for (UInt8 shifta = 0; shifta < amount_to_shift; shifta++)
        pU++;

    while (pU && I < 255 && pU[I] != 0)
    {
        if (pU[I] >= 0x80)
        {
            if (pU[I] <= 0x83)
                aStr[I] = pU[I] + 0x40;
            else if (pU[I] >= 0x84 && pU[I] <= 0x8d)
                aStr[I] = pU[I] + 0x42;
            else if (pU[I] >= 0x8e && pU[I] <= 0x91)
                aStr[I] = pU[I] + 0x44;
            else if (pU[I] >= 0x92 && pU[I] <= 0x95)
                aStr[I] = pU[I] + 0x47;
            else if (pU[I] >= 0x96 && pU[I] <= 0x9a)
                aStr[I] = pU[I] + 0x49;
            else if (pU[I] >= 0x9b && pU[I] <= 0xa4)
                aStr[I] = pU[I] + 0x4b;
            else if (pU[I] >= 0xa5 && pU[I] <= 0xa8)
                aStr[I] = pU[I] + 0x4d;
            else if (pU[I] >= 0xa9 && pU[I] <= 0xcc)
                aStr[I] = pU[I] + 0x50;
            else
            {
                switch (pU[I])
                {
                case 0xcd:
                    aStr[I] = 0xd1;
                    break;
                case 0xce:
                    aStr[I] = 0xf1;
                    break;
                case 0xcf:
                    aStr[I] = 0xbf;
                    break;
                default:
                    aStr[I] = '#';
                    break;
                }
            }
        }
        else
            aStr[I] = pU[I];

        I++;
    }

    aStr[I] = 0;
    return aStr;
}

char *GxtCharToAsciiForSaveLoad(GxtChar *pInString)
{
    GxtChar *pU = pInString;
    static char aStr[256];
    Int32 I = 0;

    while (pU && I < 256 && pU[I] != 0)
    {
        if (pU[I] > '~' || pU[I] == '/' || pU[I] == '*' || pU[I] == '?')
            aStr[I] = ' ';
        else
            aStr[I] = pU[I];

        I++;
    }

    aStr[I] = 0;
    return aStr;
}

void TextCopy(GxtChar *pOutStr, const GxtChar *pInStr)
{
    while (*pInStr)
    {
        *pOutStr++ = *pInStr++;
    }

    *pOutStr = 0;
}

bool8 CText::ReadChunkHeader(ChunkHeader *pHead, u_native FileId, UInt32 *pNumCharsRead, bool8 LoadFromMemoryCard)
{
    Char CharacterFromFile;
    UInt16 loop;
    Int32 SizeRead;

    CFileMgr::ReadBytes(FileId, (char *)pHead, sizeof(ChunkHeader));
    *pNumCharsRead += sizeof(ChunkHeader);

    return true;
}

void CText::Load(bool8 bKeepMissionText)
{
    ChunkHeader Head;
    Char Filename[18];
    Bool8 bReadKeyChunk, bReadTextChunk;
    UInt16 IgnoreLoop;
    UInt32 NumOfCharactersRead;
    Char CharacterFromFile;
    UInt16 TempUInt16;

    bUsesMultipleTextChunks = false;

    Unload(bKeepMissionText);

    CFileMgr::SetDir("TEXT");

    switch (FrontEndMenuManager.m_PrefsLanguage)
    {
    case 0:
        strcpy(Filename, "AMERICAN.GXT");
        break;
    case 1:
        strcpy(Filename, "FRENCH.GXT");
        break;
    case 2:
        strcpy(Filename, "GERMAN.GXT");
        break;
    case 3:
        strcpy(Filename, "ITALIAN.GXT");
        break;
    case 4:
        strcpy(Filename, "SPANISH.GXT");
        break;
    case 5:
        strcpy(Filename, "RUSSIAN.GXT");
        break;
    case 6:
        strcpy(Filename, "JAPANESE.GXT");
        break;
    }

    u_native FileId = CFileMgr::OpenFile(Filename, "rb");

    CFileMgr::ReadEndian(FileId, &TempUInt16, 1);
    CFileMgr::ReadEndian(FileId, &TempUInt16, 1);

    NumOfCharactersRead = 0;
    bReadTextChunk = false;
    bReadKeyChunk = false;

    while (!bReadTextChunk || !bReadKeyChunk)
    {
        ReadChunkHeader(&Head, FileId, &NumOfCharactersRead, false);

        if (Head.Size != 0)
        {
            if (strncmp(Head.Type, "TABL", 4) == 0)
            {
                MissionTextOffsets.Load(Head.Size, FileId, &NumOfCharactersRead, 0);
                bUsesMultipleTextChunks = true;
            }
            else if (strncmp(Head.Type, "TKEY", 4) == 0)
            {
                KeyArray.Load(Head.Size, FileId, &NumOfCharactersRead, false);
                bReadKeyChunk = true;
            }
            else if (strncmp(Head.Type, "TDAT", 4) == 0)
            {
                Data.Load(Head.Size, FileId, &NumOfCharactersRead, false);
                bReadTextChunk = true;
            }
            else
            {
                for (IgnoreLoop = 0; IgnoreLoop < Head.Size; IgnoreLoop++)
                {
                    CFileMgr::ReadBytes(FileId, &CharacterFromFile, 1);
                }
            }
        }
    }

    KeyArray.Update(Data.pBuffer);

    CFileMgr::CloseFile(FileId);

    strcpy(LoadedCDErrorText, GxtCharToAscii(TheText.Get("CDERROR"), 0));
    bTextIsLoaded = true;

    CFileMgr::SetDir("");

    if (!bKeepMissionText && CGame::bMissionPackGame)
    {
        while (!bMissionTextIsLoaded && CGame::bMissionPackGame)
        {
            if (FrontEndMenuManager.CheckMissionPackValidMenu())
            {
                CTimer::Suspend();
                LoadMissionPackText();
                CFileMgr::SetDir("");
                CTimer::Resume();
            }
        }
    }
}

void CText::LoadMissionPackText()
{
    ChunkHeader Head;
    UInt16 loop;
    Bool8 Found;
    // FAKEMATCH (#1233): the two ReadEndian failures below return without the original's bMissionTextIsLoaded = false
    // (already false), only to reach its size for config/nonmatching.csv; then only the end differs (ratio 0.93): those
    // failures skip the store, and the others store from r0 instead of the original's phi in r6. With the stores the
    // function is 4 bytes long and otherwise matches (ratio 0.98): the TKEY body's flag copy block (str r0, [sp, #0xc])
    // comes before the TKEY body instead of after it. Why (-debug-only=block-placement,branchfolding): MachineSink
    // splits each failure edge for its movs r6, #0 phi copy, and nothing merges the three copies before placement (one
    // instruction plus the branch is under tail-merge-size 3, and none falls through into the return block). Placement's
    // first layout is the original's (the inner loop rotated so the TKEY body comes first); then its BranchFolder merges
    // the copies into the ignore loop's, now right before the return block, so placement runs again on that order: the
    // copy block is the inner loop's top and the TKEY body, now first in function order, is force-placed after it. So
    // the original's copies were one block before placement. Not it: goto to one shared failure (at the end, in the
    // FileId test, in the ignore loop), a dead if (ReadTextDataFromMemoryCard) CloseFile in the failure bodies, the
    // success store before strcpy or Update, for (;;), dropping the FileId or ignore-loop store instead.
    // The helpers' unused locals (C, SizeRead, CharacterFromFile, loop, from the DWARF) change nothing here.
    Bool8 bReadKeyChunk, bReadTextChunk;
    Char Filename[50];
    Int16 MissionTextIndexToLoad;
    UInt16 IgnoreLoop;
    UInt32 NumOfCharactersRead;
    Int32 SizeRead;
    Char CharacterFromFile;
    bool ReadTextDataFromMemoryCard;
    UInt16 TempUInt16;

    CMessages::ClearAllMessagesDisplayedByGame(true);

    CFileMgr::SetDir("");

    MissionTextKeyArray.Unload();
    MissionTextData.Unload();

    bMissionTextIsLoaded = false;
    for (loop = 0; loop < 8; loop++)
        LoadedMissionTextName[loop] = 0;

    Found = false;
    MissionTextIndexToLoad = -1;
    u_native FileId = -1;
    ReadTextDataFromMemoryCard = false;

    CFileMgr::SetDirMyDocuments();
    sprintf(Filename, "MPACK//MPACK%d//TEXT.GXT", CGame::bMissionPackGame);
    FileId = CFileMgr::OpenFile(Filename, "rb");

    bReadKeyChunk = false;
    bReadTextChunk = false;

    if (FileId == 0)
    {
        bMissionTextIsLoaded = false;
        return;
    }

    NumOfCharactersRead = 0;

    if (CFileMgr::ReadEndian(FileId, &TempUInt16, 1) == 0)
        return;
    NumOfCharactersRead += sizeof(UInt16);

    if (CFileMgr::ReadEndian(FileId, &TempUInt16, 1) == 0)
        return;

    while (!bReadKeyChunk || !bReadTextChunk)
    {
        ReadChunkHeader(&Head, FileId, &NumOfCharactersRead, false);

        if (Head.Size != 0)
        {
            if (strncmp(Head.Type, "TKEY", 4) == 0)
            {
                MissionTextKeyArray.Load(Head.Size, FileId, &NumOfCharactersRead, false);
                bReadKeyChunk = true;
            }
            else if (strncmp(Head.Type, "TDAT", 4) == 0)
            {
                MissionTextData.Load(Head.Size, FileId, &NumOfCharactersRead, false);
                bReadTextChunk = true;
            }
            else
            {
                for (IgnoreLoop = 0; IgnoreLoop < Head.Size; IgnoreLoop++)
                {
                    SizeRead = CFileMgr::ReadBytes(FileId, &CharacterFromFile, 1);
                    if (SizeRead != 1)
                    {
                        bMissionTextIsLoaded = false;
                        return;
                    }
                }
            }
        }
    }

    MissionTextKeyArray.Update(MissionTextData.pBuffer);

    strcpy(LoadedMissionTextName, "MPNAME");

    bMissionTextIsLoaded = true;
}

void CText::GetNameOfLoadedMissionText(char *pStringToFill)
{
    strcpy(pStringToFill, LoadedMissionTextName);
}

void CText::LoadMissionText(char *pMissionTextStem)
{
    if (CGame::bMissionPackGame)
        return;

    ChunkHeader Head;
    UInt16 loop;
    Bool8 Found;
    Bool8 bReadKeyChunk, bReadTextChunk;
    Char Filename[18];
    UInt16 string_length1, string_length2;
    Int16 MissionTextIndexToLoad;
    UInt16 IgnoreLoop;
    UInt32 NumOfCharactersRead;
    Int32 SizeRead;
    Char CharacterFromFile;
    Char CheckName[10];

    CMessages::ClearAllMessagesDisplayedByGame(true);

    MissionTextKeyArray.Unload();
    MissionTextData.Unload();

    bMissionTextIsLoaded = false;
    for (loop = 0; loop < 8; loop++)
        LoadedMissionTextName[loop] = 0;

    Found = false;
    loop = 0;
    string_length1 = strlen(pMissionTextStem);
    while (loop < MissionTextOffsets.NumberOfEntries && Found == false)
    {
        string_length2 = strlen(MissionTextOffsets.OffsetEntries[loop].KeyStem);
        if (string_length1 == string_length2 &&
            strncmp(MissionTextOffsets.OffsetEntries[loop].KeyStem, pMissionTextStem, string_length1) == 0)
        {
            Found = true;
        }
        else
        {
            loop++;
        }
    }

    if (Found)
    {
        CFileMgr::SetDir("TEXT");

        switch (FrontEndMenuManager.m_PrefsLanguage)
        {
        case 0:
            strcpy(Filename, "AMERICAN.GXT");
            break;
        case 1:
            strcpy(Filename, "FRENCH.GXT");
            break;
        case 2:
            strcpy(Filename, "GERMAN.GXT");
            break;
        case 3:
            strcpy(Filename, "ITALIAN.GXT");
            break;
        case 4:
            strcpy(Filename, "SPANISH.GXT");
            break;
        case 5:
            strcpy(Filename, "RUSSIAN.GXT");
            break;
        case 6:
            strcpy(Filename, "JAPANESE.GXT");
            break;
        }

        MissionTextIndexToLoad = loop;

        CTimer::Suspend();

        Int32 SeekPosition = MissionTextOffsets.OffsetEntries[MissionTextIndexToLoad].Offset;

        u_native FileId = CFileMgr::OpenFile(Filename, "rb");

        CFileMgr::Seek(FileId, SeekPosition, 0);

        NumOfCharactersRead = 0;
        bReadTextChunk = false;
        bReadKeyChunk = false;

        for (IgnoreLoop = 0; IgnoreLoop < 8; IgnoreLoop++)
        {
            CFileMgr::ReadBytes(FileId, &CheckName[IgnoreLoop], 1);
        }

        while (!bReadTextChunk || !bReadKeyChunk)
        {
            ReadChunkHeader(&Head, FileId, &NumOfCharactersRead, false);

            if (Head.Size != 0)
            {
                if (strncmp(Head.Type, "TKEY", 4) == 0)
                {
                    MissionTextKeyArray.Load(Head.Size, FileId, &NumOfCharactersRead, false);
                    bReadKeyChunk = true;
                }
                else if (strncmp(Head.Type, "TDAT", 4) == 0)
                {
                    MissionTextData.Load(Head.Size, FileId, &NumOfCharactersRead, false);
                    bReadTextChunk = true;
                }
                else
                {
                    for (IgnoreLoop = 0; IgnoreLoop < Head.Size; IgnoreLoop++)
                    {
                        CFileMgr::ReadBytes(FileId, &CharacterFromFile, 1);
                    }
                }
            }
        }

        MissionTextKeyArray.Update(MissionTextData.pBuffer);

        CFileMgr::CloseFile(FileId);
        CTimer::Resume();
        CFileMgr::SetDir("");

        strcpy(LoadedMissionTextName, pMissionTextStem);

        anytimeMissionScript[0] = 0;

        bMissionTextIsLoaded = true;
    }
}

void CText::Unload(bool8 bKeepMissionText)
{
    CMessages::ClearAllMessagesDisplayedByGame(false);

    KeyArray.Unload();
    Data.Unload();

    bTextIsLoaded = false;

    if (!bKeepMissionText)
    {
        MissionTextKeyArray.Unload();
        MissionTextData.Unload();

        bMissionTextIsLoaded = false;
        for (Int32 loop = 0; loop < 8; loop++)
            LoadedMissionTextName[loop] = 0;
    }
}

GxtChar *CText::Get(const char *Ident)
{
    GxtChar *pReturnText;
    Bool8 Found = false;
    char ErrorString[25];
    UInt16 loop;

    if (Ident[0] == 0 || Ident[0] == ' ')
    {
        for (loop = 0; loop < 25; loop++)
            GxtErrorString[loop] = 0;

        return GxtErrorString;
    }

    pReturnText = KeyArray.Search(Ident, &Found);

    if (!Found &&
        ((CGame::bMissionPackGame && bMissionTextIsLoaded) || (bUsesMultipleTextChunks && bMissionTextIsLoaded)))
    {
        pReturnText = MissionTextKeyArray.Search(Ident, &Found);
    }

    if (!Found)
    {
        for (loop = 0; loop < 25; loop++)
            GxtErrorString[loop] = 0;

        return GxtErrorString;
    }

    return pReturnText;
}

CText::CText()
{
    LanguageCode = 'e';
    bUsesMultipleTextChunks = false;

    bMissionTextIsLoaded = false;
    for (UInt16 loop = 0; loop < 8; loop++)
        LoadedMissionTextName[loop] = 0;

    for (Int32 i = 0; i < 25; i++)
        GxtErrorString[i] = 0;
}

CText::~CText()
{
}
