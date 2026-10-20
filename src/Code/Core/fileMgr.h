// Partial: declarations are added as decompiled units need them.
#pragma once

#include "dma.h"
#include "../../OSWrapper/OS_BASE/OS/OSFile.h"
#include "../../OSWrapper/arch64define.h"

class CFileMgr
{
public:
    static void SetDir(const char *pDirName);
    static void SetDirMyDocuments();
    static u_native OpenFile(const char *pFilename, const char *pReadString);
    static u_native OpenFileForWriting(const char *pFilename);
    static int32 ReadBytes(u_native id, char *pData, int32 size);
    // the DWARF has a local err; the return value is from CAEBankLoader's users (the bytes read, or 0 on an error)
    template <typename T>
    static int32 ReadEndian(u_native id, T *pData, int32 count)
    {
        int32 err = OS_FileRead((OSFile)id, pData, sizeof(T) * count);
        if (err != 0)
            return 0;
        return sizeof(T) * count;
    }
    static int32 Read_old(u_native id, char *pData, int32 size);
    static int32 Write(u_native id, char *pData, int32 size);
    static bool ReadLine(u_native id, char *pLine, int32 maxLen);
    static bool Seek(u_native id, int32 offset, int32 origin);
    static int32 CloseFile(u_native id);
    static int GetErrorReadWrite(u_native FileHandle);
    static int32 GetTotalSize(u_native id);
};
