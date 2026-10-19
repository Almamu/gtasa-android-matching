#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"

class CBaseModelInfo;

class CModelInfoAccelerator
{
    uint16 *m_pArrayModelInfoIds;
    uint16 m_nModelInfosAdded;
    char m_FileName[20];
    bool m_bHasRun;
    bool m_bFileFound;
    void AllocModelInfoIds();
    void FreeModelInfoIds();
    bool GetModelInfoIdFile();
    void EndOfLoadPhase();
    void AddModelInfoId(uint16 id);
public:
    CModelInfoAccelerator();
    ~CModelInfoAccelerator();
    void Init();
    void Begin(char *pFileName);
    void End(char *pFileName);
    uint16 GetNextModelInfoId();
    void GetEntry(CBaseModelInfo **ppModelInfo, int32 *pIndex, char *pName);
};
