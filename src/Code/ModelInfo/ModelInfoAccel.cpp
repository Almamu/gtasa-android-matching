#include "modelinfoaccel.h"
#include "ModelInfo.h"
#include "../Core/fileMgr.h"
#include <string.h>

CModelInfoAccelerator gModelInfoAccelerator;

CModelInfoAccelerator::CModelInfoAccelerator()
{
    Init();
}

CModelInfoAccelerator::~CModelInfoAccelerator()
{
}

void CModelInfoAccelerator::Init()
{
    m_nModelInfosAdded = 0;
    m_bFileFound = false;
    m_pArrayModelInfoIds = NULL;
    m_bHasRun = false;
    strcpy(m_FileName, "");
}

bool CModelInfoAccelerator::GetModelInfoIdFile()
{
    u_native fid = CFileMgr::OpenFile(m_FileName, "rb");

    m_bFileFound = (fid != 0);

    AllocModelInfoIds();

    if (fid)
    {
        CFileMgr::ReadEndian(fid, m_pArrayModelInfoIds, 20550);

        CFileMgr::CloseFile(fid);
    }

    return m_bFileFound;
}

void CModelInfoAccelerator::EndOfLoadPhase()
{
    if (!m_bFileFound)
    {
        u_native fid = CFileMgr::OpenFileForWriting(m_FileName);

        if (fid)
        {
            CFileMgr::Write(fid, (char *)m_pArrayModelInfoIds, 20550 * sizeof(uint16));

            CFileMgr::CloseFile(fid);
        }
    }

    FreeModelInfoIds();
}

void CModelInfoAccelerator::AddModelInfoId(uint16 id)
{
    m_pArrayModelInfoIds[m_nModelInfosAdded] = id;
    m_nModelInfosAdded++;
}

uint16 CModelInfoAccelerator::GetNextModelInfoId()
{
    uint16 id = m_pArrayModelInfoIds[m_nModelInfosAdded];
    m_nModelInfosAdded++;
    return id;
}

void CModelInfoAccelerator::AllocModelInfoIds()
{
    m_pArrayModelInfoIds = new uint16[20550];

    memset(m_pArrayModelInfoIds, 0, 20550 * sizeof(uint16));
}

void CModelInfoAccelerator::FreeModelInfoIds()
{
    delete[] m_pArrayModelInfoIds;
    m_pArrayModelInfoIds = NULL;
}

void CModelInfoAccelerator::GetEntry(CBaseModelInfo **ppModelInfo, int32 *pIndex, char *pName)
{
    if (m_bFileFound)
    {
        *ppModelInfo = CModelInfo::GetModelInfoFast(this, pName, pIndex);
    }
    else
    {
        *ppModelInfo = CModelInfo::GetModelInfo(pName, pIndex);

        if (*ppModelInfo)
            AddModelInfoId(*pIndex);
        else
            AddModelInfoId(-1);
    }
}

void CModelInfoAccelerator::Begin(char *pFileName)
{
    strcpy(m_FileName, pFileName);

    if (!m_bHasRun)
        GetModelInfoIdFile();
}

void CModelInfoAccelerator::End(char *pFileName)
{
    if (m_bHasRun)
        return;

    gModelInfoAccelerator.EndOfLoadPhase();
    m_bHasRun = true;
}
