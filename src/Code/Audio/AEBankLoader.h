#pragma once

#include "../Core/dma.h"

typedef struct
{
    int BankOffset;
    int LoopStartOffset;
    unsigned short Frequency;
    short Headroom;
} tSound;

typedef struct
{
    unsigned int SRAMAddress;
    unsigned int NumBytes;
    int LoadSemaID;
    int PlaySemaID;
    short Bank;
    short NumSounds;
    tSound Sounds[400];
} tBankSlot;

typedef struct
{
    unsigned char PackFile;
    unsigned int FileOffset;
    unsigned int NumBytes;
} tBankLookup;

typedef struct
{
    char BaseFilename[9];
    unsigned int FileCopyLSNs[10];
} tSfxPackFile;

class CAEBankLoader
{
protected:
    tBankSlot *m_pBankSlotData;
    tBankLookup *m_pBankLookupData;
    tSfxPackFile *m_pSfxPakLookupData;
    Int16 m_nBankSlotCount;
    Int16 m_nBankCount;
    Int16 m_nSfxPakCount;
    Int16 m_lastBankSlotLoaded;
    Bool8 m_bInitialised;

public:
    CAEBankLoader();
    ~CAEBankLoader();
    Bool8 Initialise();

protected:
    tBankLookup *GetBankLookup(UInt16 BankID);
    Bool8 LoadBankSlotFile();
    Bool8 LoadBankLookupFile();
    Bool8 LoadSFXPakLookupFile();
};
