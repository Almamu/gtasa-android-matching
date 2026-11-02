// OSWrapper/OS_AND/BUILD/jnilibs/nv_file/nv_file.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_file/nv_file.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_apk_file/nv_apk_file.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_util/nv_util.h"

typedef struct
{
    int type;
    FILE *handle;
} NvFileHandle;

void NvFInit()
{
}

// Not matching (config/nonmatching.csv: the build takes the original's bytes), same size (524 bytes): the original
// loads ReadApkAsZip (an i1 after GlobalOpt, with no debug location, so it sits in line 87's row) before the appPrefix
// branch's sprintf and stores handle->type = 0 after it; ours loads it after the store. The line table puts
// handle->type = 0 (90) and the APK test (91, its first "&&" at column 29: no parentheses around the condition) after
// the if/else.
NvFile *NvFOpen(const char *appPrefix, const char *path, bool userOnly, bool checkAPK)
{
    NvFileHandle *handle = (NvFileHandle *)malloc(sizeof(NvFileHandle));
    static int baseRootIndex = -1;
    static char baseRoot[128];
    static bool ReadApkAsZip = false;
    char buf[512];
    if (!appPrefix)
    {
        if (path[0] == '/')
        {
            if (strstr(path, "/data/app"))
            {
                ReadApkAsZip = true;
                sprintf(buf, "%s", path);
            }
            else
            {
                if (baseRootIndex == -1)
                {
                    char *baseStr = strstr(StorageRootBuffer, "/Android");
                    if (!baseStr)
                        baseStr = strstr(StorageRootBuffer, "/android");
                    if (baseStr)
                    {
                        baseRootIndex = baseStr - StorageRootBuffer;
                        strncpy(baseRoot, StorageRootBuffer, baseRootIndex);
                        baseRoot[baseRootIndex] = 0;
                    }
                    else
                    {
                        strcpy(baseRoot, StorageBaseRootBuffer);
                        baseRootIndex = strlen(baseRoot);
                    }
                }
                sprintf(buf, "%s/%s", baseRoot, path);
            }
        }
        else
            sprintf(buf, "%s%s", StorageRootBuffer, path);
    }
    else
        sprintf(buf, "%s/%s%s", StorageRootBuffer, appPrefix, path);
    handle->type = 0;
    handle->handle = (appPrefix && !ReadApkAsZip && checkAPK && !userOnly) ? (FILE *)NvAPKOpen(path) : NULL;
    if (!handle->handle)
    {
        FILE *fp = fopen(buf, "rb");
        if (fp)
        {
            handle->type = 1;
            handle->handle = fp;
        }
        else
        {
            free(handle);
            handle = NULL;
        }
    }
    return handle;
}

int NvFIsApkFile(NvFile *file)
{
    NvFileHandle *handle = (NvFileHandle *)file;
    return handle->type != 1;
}

void NvFClose(NvFile *file)
{
    NvFileHandle *handle = (NvFileHandle *)file;
    if (handle->type == 1)
        fclose(handle->handle);
    else
        NvAPKClose(handle->handle);
    free(handle);
}

int NvFGetc(NvFile *stream)
{
    NvFileHandle *handle = (NvFileHandle *)stream;
    if (handle->type == 1)
        return fgetc(handle->handle);
    else
        return NvAPKGetc(handle->handle);
}

char *NvFGets(char *s, int size, NvFile *stream)
{
    NvFileHandle *handle = (NvFileHandle *)stream;
    if (handle->type == 1)
        return fgets(s, size, handle->handle);
    else
        return NvAPKGets(s, size, handle->handle);
}

size_t NvFSize(NvFile *stream)
{
    NvFileHandle *handle = (NvFileHandle *)stream;
    if (handle->type == 1)
    {
        long pos = ftell(handle->handle);
        fseek(handle->handle, 0, SEEK_END);
        long size = ftell(handle->handle);
        fseek(handle->handle, pos, SEEK_SET);
        return size;
    }
    else
        return NvAPKSize(handle->handle);
}

long int NvFSeek(NvFile *stream, long int offset, int type)
{
    NvFileHandle *handle = (NvFileHandle *)stream;
    if (handle->type == 1)
        return fseek(handle->handle, offset, type);
    else
        return NvAPKSeek(handle->handle, offset, type);
}

long int NvFTell(NvFile *stream)
{
    NvFileHandle *handle = (NvFileHandle *)stream;
    if (handle->type == 1)
        return ftell(handle->handle);
    else
        return NvAPKTell(handle->handle);
}

size_t NvFRead(void *ptr, size_t size, size_t nmemb, NvFile *stream)
{
    NvFileHandle *handle = (NvFileHandle *)stream;
    if (handle->type == 1)
        return fread(ptr, size, nmemb, handle->handle);
    else
        return NvAPKRead(ptr, size, nmemb, handle->handle);
}

int NvFEOF(NvFile *stream)
{
    NvFileHandle *handle = (NvFileHandle *)stream;
    if (handle->type == 1)
        return feof(handle->handle);
    else
        return NvAPKEOF(handle->handle);
}
