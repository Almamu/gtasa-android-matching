// Doesn't match yet (24 of 25 functions match): ReadLine. The original's loop that strips carriage returns runs as
// two nested loops (one advancing over plain characters, one restarted after each removed '\r') and is 312 bytes;
// every shape tried here compiles to one loop (222-296 bytes).
#include "fileMgr.h"
#include "../../OSWrapper/OS_BASE/LIB/LIBZipFile.h"
#include <stdlib.h>
#include <string.h>

// defined in OS_AND and Code/FrontEnd/MobileMenu.cpp; which headers declare them isn't in the DWARF. The call's
// result is compared with 1, so it's an int here (unconfirmed)
char *OS_FileGetArchiveName(OSFileArchive type);
int OS_ServiceAppCommand(const char *cmd, const char *args);
void AddAmazonFiles(bool loadTexdb);

OSFileDataArea CFileMgr::fileDataArea;
char CFileMgr::ms_rootDirName[128];
char CFileMgr::ms_dirName[128];
int32 CFileMgr::ms_dualLayer;
uint32 CFileMgr::ms_layerStart;

void CFileMgr::Initialise()
{
    char *zipFileName;
    ZIPFile *zip;

    zipFileName = OS_FileGetArchiveName(OSFA_DataMain);

    zip = ZIP_FileCreate(zipFileName);
    if (zip)
        ZIP_AddStorage(zip);

    free(zipFileName);

    zipFileName = OS_FileGetArchiveName(OSFA_DataPatch);

    zip = ZIP_FileCreate(zipFileName);
    if (zip)
        ZIP_AddStorage(zip);

    free(zipFileName);

    if (OS_ServiceAppCommand("IsAmazonBuild", "") == 1)
        AddAmazonFiles(false);

    fileDataArea = OSFDA_Storage;
}

void CFileMgr::ChangeDir(const char *pDirName)
{
    fileDataArea = OSFDA_Storage;

    if (*pDirName == '\\')
    {
        strcpy(ms_dirName, ms_rootDirName);
        pDirName++;
    }

    if (*pDirName != '\0')
    {
        strcat(ms_dirName, pDirName);
        if (pDirName[strlen(pDirName) - 1] != '\\')
            strcat(ms_dirName, "\\");
    }
}

void CFileMgr::SetDir(const char *pDirName)
{
    fileDataArea = OSFDA_Storage;

    strcpy(ms_dirName, ms_rootDirName);
    if (*pDirName != '\0')
    {
        strcat(ms_dirName, pDirName);
        if (pDirName[strlen(pDirName) - 1] != '\\')
            strcat(ms_dirName, "\\");
    }
}

void CFileMgr::SetDirMyDocuments()
{
    fileDataArea = OSFDA_User;
}

OSFileError OSWOpenFile(OSFileDataArea area, OSFile *intoFile, const char *filename, OSFileAccessType type)
{
    if (strchr(filename, ':'))
        return OS_FileOpen(area, intoFile, filename, type);

    char buffer[512];
    strcpy(buffer, CFileMgr::ms_dirName);
    strcat(buffer, filename);

    return OS_FileOpen(area, intoFile, buffer, type);
}

u_native CFileMgr::LoadFile(const char *pFilename, uint8 *pBuffer, int32 bufferSize, const char *pReadString)
{
    OSFile toLoad;
    OSFileError err = OSWOpenFile(fileDataArea, &toLoad, pFilename, OSFAT_Read);

    if (err != OSFE_NoError)
        return -1;

    unsigned int readSize = OS_FileSize(toLoad);

    if (readSize < (unsigned int)bufferSize)
        bufferSize = readSize;

    OS_FileRead(toLoad, pBuffer, bufferSize);
    pBuffer[bufferSize] = 0;

    OS_FileClose(toLoad);

    return bufferSize;
}

u_native CFileMgr::OpenFile(const char *pFilename, const char *pReadString)
{
    void *id = NULL;

    if (pReadString[0] == 'a')
        return 0;

    OSFileAccessType type = pReadString[0] == 'w' ? OSFAT_Write : OSFAT_Read;

    OSFileError err = OSWOpenFile(fileDataArea, &id, pFilename, type);
    if (err != OSFE_NoError)
        return 0;

    return (u_native)id;
}

u_native CFileMgr::OpenFileForWriting(const char *pFilename)
{
    return OpenFile(pFilename, "wb");
}

u_native CFileMgr::OpenFileForAppending(const char *pFilename)
{
    return OpenFile(pFilename, "a");
}

int32 CFileMgr::Read_old(u_native id, char *pData, int32 size)
{
    OSFileError err = OS_FileRead((OSFile)id, pData, size);
    if (err != OSFE_NoError)
        return 0;

    return size;
}

int32 CFileMgr::ReadBytes(u_native id, char *pData, int32 size)
{
    OSFileError err = OS_FileRead((OSFile)id, pData, size);
    if (err != OSFE_NoError)
        return 0;

    return size;
}

int32 CFileMgr::Write(u_native id, char *pData, int32 size)
{
    OSFileError err = OS_FileWrite((OSFile)id, pData, size);
    if (err != OSFE_NoError)
        return 0;

    return size;
}

bool CFileMgr::Seek(u_native id, int32 offset, int32 origin)
{
    switch (origin)
    {
    case SEEK_CUR:
        OS_FileSetPosition((OSFile)id, OS_FileGetPosition((OSFile)id) + offset);
        break;
    case SEEK_END:
        OS_FileSetPosition((OSFile)id, OS_FileSize((OSFile)id) + offset);
        break;
    case SEEK_SET:
        OS_FileSetPosition((OSFile)id, offset);
        break;
    default:
        return false;
    }

    return true;
}

bool CFileMgr::ReadLine(u_native id, char *pLine, int32 maxLen)
{
    int curFilePos = OS_FileGetPosition((OSFile)id);
    OSFileError err = OS_FileRead((OSFile)id, pLine, maxLen - 1);

    if (err == OSFE_EndOfFile)
    {
        int numRead = 0;

        OS_FileSetPosition((OSFile)id, curFilePos);
        while (OS_FileRead((OSFile)id, &pLine[numRead], 1) == OSFE_NoError)
        {
            const char &justRead = pLine[numRead];

            if (++numRead == maxLen - 1 || justRead == '\n')
                break;
            if (justRead == '\r')
                numRead--;
        }

        pLine[numRead] = '\0';

        return numRead != 0;
    }
    else if (err != OSFE_NoError)
        return false;

    char *curChar = pLine;
    int curPos = 0;
    int carriageReturns = 0;

    while (curPos < maxLen && *curChar != '\n')
    {
        if (*curChar == '\r')
        {
            memmove(curChar, curChar + 1, maxLen - curPos - 1);
            maxLen--;
            carriageReturns++;
        }
        else
        {
            curChar++;
            curPos++;
        }
    }

    if (pLine[curPos] != '\n')
        pLine[maxLen] = '\0';
    else
    {
        pLine[curPos] = '\0';
        OS_FileSetPosition((OSFile)id, curFilePos + curPos + carriageReturns + 1);
    }

    return true;
}

int32 CFileMgr::CloseFile(u_native id)
{
    return OS_FileClose((OSFile)id) != OSFE_NoError;
}

int32 CFileMgr::GetTotalSize(u_native id)
{
    return OS_FileSize((OSFile)id);
}

int32 CFileMgr::Tell(u_native id)
{
    return OS_FileGetPosition((OSFile)id);
}

void CFileMgr::InitCdSystem()
{
}

void CFileMgr::InitCd()
{
}

int CFileMgr::GetErrorReadWrite(u_native FileHandle)
{
    return 0;
}

int32 CFileMgr::GetCdError()
{
    return 0;
}

const char *CFileMgr::GetCdErrorString(int32 err)
{
    return NULL;
}

bool CFileMgr::GetCdFile(const char *pFilename, uint32 &posn, uint32 &size)
{
    return false;
}

int32 CFileMgr::ReadCd(uint32 sector, char *pData, uint32 size)
{
    return 0;
}

bool CFileMgr::SyncCd()
{
    return false;
}
