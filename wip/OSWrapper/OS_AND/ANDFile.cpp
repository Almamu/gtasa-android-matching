// OSWrapper/OS_AND/ANDFile.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_file/nv_file.h"
#include "OSWrapper/OS_BASE/OS/OSFile.h"
#include "OSWrapper/OS_BASE/OS/OSMutex.h"
#include "OSWrapper/OS_BASE/LIB/LIBZipFile.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_util/nv_util.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/war_media/war_media.h"

int MaxAsyncReadMultiply = 1;

void OS_FileSetAsyncReadMultiple(int val)
{
    MaxAsyncReadMultiply = val;
}

const char *BasePath;
OSMutex fileMutex;

void AND_FileInitialize()
{
    fileMutex = OS_MutexCreate("FileMutex");
}

void AND_FileCleanup()
{
    OS_MutexDelete(fileMutex);
    fileMutex = NULL;
}

void AsyncFileLock()
{
    OS_MutexObtain(fileMutex);
}

void AsyncFileUnlock()
{
    OS_MutexRelease(fileMutex);
}

struct AndroidFile
{
    NvFile *readFileHandle;
    FILE *writeFileHandle;
    bool fileAsync;
    bool justCreated;
    char *readBuffer;
    int numReadBytes;
    AndroidFile *nextAsyncFile;
    int subLength;
    int subOffset;
    static AndroidFile *firstAsyncFile;

    AndroidFile()
    {
        readFileHandle = NULL;
        writeFileHandle = NULL;
        fileAsync = false;
        justCreated = false;
        readBuffer = NULL;
        nextAsyncFile = NULL;
        subLength = -1;
        subOffset = 0;
    }
    ~AndroidFile()
    {
        if (fileAsync)
        {
            if (readBuffer)
                AsyncFlush();
            RemoveFromList();
        }
    }
    void InitAsync()
    {
        AsyncFileLock();
        fileAsync = true;
        nextAsyncFile = firstAsyncFile;
        firstAsyncFile = this;
        AsyncFileUnlock();
    }
    void RemoveFromList()
    {
        AsyncFileLock();
        AndroidFile *curFile = firstAsyncFile;
        if (curFile == this)
            firstAsyncFile = nextAsyncFile;
        else
        {
            do
            {
                if (curFile->nextAsyncFile == this)
                {
                    curFile->nextAsyncFile = nextAsyncFile;
                    break;
                }
                curFile = curFile->nextAsyncFile;
            } while (curFile);
        }
        nextAsyncFile = NULL;
        AsyncFileUnlock();
    }
    bool UpdateRead(int numBytes)
    {
        AsyncFileLock();
        if (!readBuffer)
        {
            AsyncFileUnlock();
            return true;
        }
        if (numReadBytes > numBytes)
        {
            NvFRead(readBuffer, 1, numBytes, readFileHandle);
            readBuffer += numBytes;
            numReadBytes -= numBytes;
            AsyncFileUnlock();
            return false;
        }
        NvFRead(readBuffer, 1, numReadBytes, readFileHandle);
        readBuffer = NULL;
        AsyncFileUnlock();
        return true;
    }
    OSFileError ReadAsync(void *intoBuffer, int numBytes)
    {
        if (readBuffer)
            AsyncFlush();
        readBuffer = (char *)intoBuffer;
        numReadBytes = numBytes;
        return OSFE_NoError;
    }
    int SizeAsync()
    {
        if (readBuffer)
            AsyncFlush();
        return NvFSize(readFileHandle);
    }
    OSFileError SetPositionAsync(int position)
    {
        if (readBuffer)
            AsyncFlush();
        if (subLength >= 0)
            position += subOffset;
        return NvFSeek(readFileHandle, position, SEEK_SET) == 0 ? OSFE_NoError : OSFE_UnknownError;
    }
    OSFileError AsyncState() { return readBuffer ? OSFE_IOPending : OSFE_NoError; }
    OSFileError AsyncFlush()
    {
        AsyncFileLock();
        if (readBuffer)
        {
            NvFRead(readBuffer, 1, numReadBytes, readFileHandle);
            readBuffer = NULL;
        }
        AsyncFileUnlock();
        return OSFE_NoError;
    }
};

AndroidFile *AndroidFile::firstAsyncFile;

// TODO: same size; curFile and maxRead come out in swapped registers (r4/r5). Tried: for/while/do loops, the
// first-file test inside or outside the deltaTime test, maxRead computed in one or two statements
void AND_FileUpdate(double deltaTime)
{
    AsyncFileLock();
    AndroidFile *curFile = AndroidFile::firstAsyncFile;
    if (deltaTime <= 0.1)
        deltaTime = 0.1;
    if (deltaTime > 0 && curFile)
    {
        int maxRead = (int)(deltaTime * 768.0 * 1024.0) * MaxAsyncReadMultiply;
        if (maxRead < 0x1400)
            maxRead = 0x1400;
        do
        {
            curFile->UpdateRead(maxRead);
            curFile = curFile->nextAsyncFile;
        } while (curFile);
    }
    AsyncFileUnlock();
}

void OS_SetFilePathOffset(const char *offset)
{
    if (BasePath)
        free((void *)BasePath);
    BasePath = strdup(offset);
}

char *OS_FileGetArchiveName(OSFileArchive type)
{
    return AND_FileGetArchiveName(type);
}

bool OS_FileFromApk(OSFile *intoFile)
{
    return NvFIsApkFile(((AndroidFile *)intoFile)->readFileHandle);
}

// TODO: 852 bytes against 844: register allocation; the original spills file and intoFile to the stack and keeps
// filename and access in registers
OSFileError OS_FileOpen(OSFileDataArea area, OSFile *intoFile, const char *filename, OSFileAccessType access)
{
    const bool useStorage = area == OSFDA_User || access == OSFAT_Write || access == OSFAT_ReadWrite;
    AndroidFile *file = new AndroidFile;
    if (!strncmp(filename, ".\\", 2))
        filename += 2;
    if (!strncmp(filename, "./", 2))
        filename += 2;
    if (!BasePath)
        BasePath = strdup("");
    int strSize = strlen(filename) + strlen(BasePath) + strlen(StorageRootBuffer) + 10;
    int basepathLen;
    char *newPath = (char *)malloc(strSize);
    if (useStorage)
    {
        basepathLen = strlen(StorageRootBuffer) + strlen(BasePath) + 1;
        sprintf(newPath, "%s/%s", StorageRootBuffer, BasePath);
        mkdir(newPath, 0777);
        strcat(newPath, filename);
    }
    else
    {
        basepathLen = strlen(BasePath);
        strcpy(newPath, BasePath);
        strcat(newPath, filename);
    }
    char *endChar = newPath + strlen(newPath) - 1;
    while (*endChar == ' ')
    {
        *endChar = 0;
        endChar--;
    }
    char *charToConvert = strchr(newPath, '\\');
    while (charToConvert)
    {
        *charToConvert = '/';
        charToConvert = strchr(newPath, '\\');
    }
    switch (access)
    {
    case OSFAT_Read:
    case OSFAT_ReadAsync:
        if (!useStorage && filename[0] == '/')
            file->readFileHandle = NvFOpen(NULL, filename, false, true);
        if (!file->readFileHandle)
            file->readFileHandle = NvFOpen(BasePath, newPath + basepathLen, useStorage, true);
        break;
    case OSFAT_Write:
        file->writeFileHandle = fopen(newPath, "wb");
        break;
    case OSFAT_ReadWrite:
        file->writeFileHandle = fopen(newPath, "rb+");
        if (!file->writeFileHandle)
        {
            file->writeFileHandle = fopen(newPath, "wb+");
            file->justCreated = true;
        }
        break;
    }
    free(newPath);
    if (!useStorage && !file->readFileHandle)
    {
        OSFile zipFile = ZIPFile::OpenFromStorage(filename, access);
        if (zipFile)
        {
            *intoFile = zipFile;
            return OSFE_NoError;
        }
    }
    if (access == OSFAT_ReadAsync && file->readFileHandle && !NvFIsApkFile(file->readFileHandle))
        file->InitAsync();
    if (file->readFileHandle || file->writeFileHandle)
    {
        *intoFile = file;
        return OSFE_NoError;
    }
    *intoFile = NULL;
    delete file;
    return OSFE_FileNotFound;
}

void OS_FileSubHandle(OSFile file, int offset, int length)
{
    AndroidFile *aFile = (AndroidFile *)file;
    OS_FileSetPosition(file, offset);
    aFile->subLength = length;
    aFile->subOffset += offset;
}

OSFileError OS_FileClose(OSFile file)
{
    AndroidFile *aFile = (AndroidFile *)file;
    if (!aFile)
        return OSFE_FileNotFound;
    if (aFile->fileAsync)
        aFile->AsyncFlush();
    if (aFile->writeFileHandle)
        fclose(aFile->writeFileHandle);
    else if (aFile->readFileHandle)
        NvFClose(aFile->readFileHandle);
    delete aFile;
    return OSFE_NoError;
}

OSFileError OS_FileRead(OSFile file, void *buffer, int numBytes)
{
    AndroidFile *aFile = (AndroidFile *)file;
    if (numBytes == 0)
        return OSFE_NoError;
    if (aFile->fileAsync)
        return aFile->ReadAsync(buffer, numBytes);
    {
        int ret;
        if (aFile->subLength >= 0)
        {
            int pos = NvFTell(aFile->readFileHandle);
            int offset = pos - aFile->subOffset;
            if (offset + numBytes > aFile->subLength)
            {
                int readnum = aFile->subLength - offset;
                if (readnum > 0)
                    NvFRead(buffer, 1, readnum, aFile->readFileHandle);
                return OSFE_EndOfFile;
            }
        }
        if (aFile->readFileHandle)
            ret = NvFRead(buffer, 1, numBytes, aFile->readFileHandle);
        else
            ret = fread(buffer, 1, numBytes, aFile->writeFileHandle);
        if (ret == numBytes)
            return OSFE_NoError;
    }
    if (aFile->readFileHandle && NvFEOF(aFile->readFileHandle))
        return OSFE_EndOfFile;
    if (aFile->writeFileHandle && feof(aFile->writeFileHandle))
        return OSFE_EndOfFile;
    return OSFE_UnknownError;
}

OSFileError OS_FileWrite(OSFile file, const void *buffer, int numBytes)
{
    AndroidFile *aFile = (AndroidFile *)file;
    int ret = fwrite(buffer, 1, numBytes, aFile->writeFileHandle);
    aFile->justCreated = false;
    return ret == numBytes ? OSFE_NoError : OSFE_UnknownError;
}

OSFileError OS_FileDelete(OSFileDataArea area, const char *filename)
{
    bool ret = AND_FileDelete(filename);
    return OSFE_NoError;
}

int OS_FileSize(OSFile file)
{
    AndroidFile *aFile = (AndroidFile *)file;
    if (aFile->writeFileHandle)
    {
        if (aFile->justCreated)
            return 0;
        long pos = ftell(aFile->writeFileHandle);
        fseek(aFile->writeFileHandle, 0, SEEK_END);
        long size = ftell(aFile->writeFileHandle);
        fseek(aFile->writeFileHandle, pos, SEEK_SET);
        return size;
    }
    if (!aFile->readFileHandle)
        return -1;
    if (aFile->fileAsync)
        return aFile->SizeAsync();
    if (aFile->subLength >= 0)
        return aFile->subLength;
    return NvFSize(aFile->readFileHandle);
}

// TODO: 108 bytes against 176: the original keeps two inlined NvFSeek copies (one shared with SetPositionAsync for
// subLength >= 0, one for the plain seek, which tests the result with a branch); ours merges them
OSFileError OS_FileSetPosition(OSFile file, int position)
{
    OSFileError ret = OSFE_NoError;
    if (((AndroidFile *)file)->writeFileHandle)
    {
        if (fseek(((AndroidFile *)file)->writeFileHandle, position, SEEK_SET) != 0)
            ret = OSFE_UnknownError;
    }
    else if (!((AndroidFile *)file)->readFileHandle)
        ret = OSFE_UnknownError;
    else if (((AndroidFile *)file)->fileAsync)
        ret = ((AndroidFile *)file)->SetPositionAsync(position);
    else
    {
        AndroidFile *tFile = (AndroidFile *)file;
        if (tFile->subLength >= 0)
            ret = NvFSeek(tFile->readFileHandle, position + tFile->subOffset, SEEK_SET) == 0 ? OSFE_NoError
                                                                                             : OSFE_UnknownError;
        else if (NvFSeek(tFile->readFileHandle, position, SEEK_SET) != 0)
            ret = OSFE_UnknownError;
    }
    return ret;
}

int OS_FileGetPosition(OSFile file)
{
    AndroidFile *aFile = (AndroidFile *)file;
    if (aFile->writeFileHandle)
        return ftell(aFile->writeFileHandle);
    int pos = NvFTell(aFile->readFileHandle);
    if (aFile->subLength >= 0)
        pos -= aFile->subOffset;
    return pos;
}

OSFileError OS_FileGetState(OSFile file)
{
    AndroidFile *aFile = (AndroidFile *)file;
    if (!aFile->fileAsync)
        return OSFE_NoError;
    return aFile->AsyncState();
}

OSFileError OS_FileFlush(OSFile file)
{
    AndroidFile *aFile = (AndroidFile *)file;
    if (aFile->fileAsync)
        return aFile->AsyncFlush();
    return OSFE_NoError;
}

OSFileError OS_FileRename(OSFileDataArea area, const char *oldFilename, const char *newFilename, bool overWrite)
{
    bool ret = AND_FileRename(oldFilename, newFilename, overWrite);
    return ret ? OSFE_NoError : OSFE_UnknownError;
}

void OS_FileSetNoBackup(const char *filename)
{
}

OSDate OS_FileGetDate(OSFileDataArea area, const char *filename)
{
    struct stat st;
    int ret;
    char *path = (char *)malloc(strlen(filename) + strlen(BasePath) + strlen(StorageRootBuffer) + 10);
    if (area == OSFDA_User)
    {
        sprintf(path, "%s/%s", StorageRootBuffer, BasePath);
        strcat(path, filename);
        ret = stat(path, &st);
        free(path);
    }
    else
    {
        strcpy(path, BasePath);
        strcat(path, filename);
        ret = stat(path, &st);
    }
    if (ret == 0)
        return st.st_mtime;
    return 0;
}

bool OS_FileCreateDirectory(OSFileDataArea area, const char *filepath)
{
    return false;
}

const char **OS_FileListUserFiles()
{
    char path[512];
    sprintf(path, "%s/%s", StorageRootBuffer, BasePath);
    DIR *dir = opendir(path);
    char **list = (char **)malloc(0x10400);
    memset(list, 0, 0x400);
    if (dir)
    {
        char *strPtr = (char *)(list + 256);
        int count = 0;
        struct dirent *ent;
        while ((ent = readdir(dir)))
        {
            if (ent->d_name[0] != '.' && strncmp(ent->d_name, "fs_", 3))
            {
                strcpy(strPtr, ent->d_name);
                list[count++] = strPtr;
                strPtr += strlen(strPtr) + 1;
            }
        }
        closedir(dir);
    }
    return (const char **)list;
}
