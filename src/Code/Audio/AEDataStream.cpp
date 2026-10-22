#include "AEDataStream.h"
#include <stdio.h>
#include "AEStreamTransformer.h"

typedef unsigned long DWORD;

CAEStreamTransformer AEStreamTransformer;

CAEDataStream::CAEDataStream(int ID, char *pFileName, int start, int size, bool bEncrypted)
    : m_bInitialised(false),
      m_pFileName(pFileName),
      m_ID(ID),
      m_start(start),
      m_size(size),
      m_cur(0),
      m_cRefs(1),
      m_bEncrypted(bEncrypted),
      m_pHeader(NULL)
{
}

CAEDataStream::~CAEDataStream()
{
    if (m_bInitialised)
        Close();

    if (m_pFileName)
    {
        delete[] m_pFileName;
        m_pFileName = NULL;
    }
}

size_t CAEDataStream::FillBuffer(void *dest, size_t destSize)
{
    DWORD dwBytes;

    DWORD toRead = m_size - m_cur > destSize ? destSize : m_size - m_cur;

    OSFileError err = OS_FileRead(m_File, dest, toRead);
    dwBytes = toRead;

    if (m_bEncrypted)
        AEStreamTransformer.TransformBuffer(dest, dwBytes, m_cur);

    m_cur += dwBytes;

    return dwBytes;
}

long CAEDataStream::GetCurrentPosition()
{
    return OS_FileGetPosition(m_File) - m_start;
}

int CAEDataStream::Seek(long pos, int whence)
{
    long p = pos;

    switch (whence)
    {
    case SEEK_SET:
        p = pos + m_start;
        break;
    case SEEK_CUR:
        p = OS_FileGetPosition(m_File) + pos;
        break;
    case SEEK_END:
        p = m_size - pos + m_start;
        break;
    }

    OS_FileSetPosition(m_File, p);
    m_cur = p - m_start;

    return m_cur;
}

int CAEDataStream::Close()
{
    m_bInitialised = false;
    OS_FileClose(m_File);
    return 0;
}

bool CAEDataStream::Initialise()
{
    if (m_bInitialised)
        return true;

    bool ret = false;

    m_File = NULL;
    OSFileError err = OS_FileOpen(OSFDA_Storage, &m_File, m_pFileName, OSFAT_Read);

    if (err == OSFE_NoError)
    {
        Seek(0, SEEK_SET);
        m_bInitialised = true;

        if (m_size == 0)
            m_size = OS_FileSize(m_File);

        ret = true;
    }

    return ret;
}
