#include <stdio.h>
#include "../../../Code/Core/fileMgr.h"

void InternalRegisterShader(unsigned int flags);

unsigned int regShaders[1200];
bool dirtyCache;
int curNumShaders;

void InitShaderCache()
{
    u_native shaderFile = CFileMgr::OpenFile("scache.txt", "r");
    if (shaderFile)
    {
        char buffer[256];
        while (CFileMgr::ReadLine(shaderFile, buffer, 256))
        {
            unsigned int flag = 0;
            sscanf(buffer, "%x", &flag);
            InternalRegisterShader(flag);
        }
        CFileMgr::CloseFile(shaderFile);
        dirtyCache = false;
    }
}

void InternalRegisterShader(unsigned int flags)
{
    for (unsigned int i = 0; i < 1200; i++)
    {
        if (regShaders[i] == flags)
            return;
        if (regShaders[i] == 0)
        {
            regShaders[i] = flags;
            dirtyCache = true;
            curNumShaders++;
            return;
        }
    }
}

void RegisterShader(unsigned int flags)
{
}

unsigned int *GetRegisteredShaders()
{
    return regShaders;
}

int GetRegisteredShaderCount()
{
    return curNumShaders;
}

int ShaderSort(const void *A, const void *B)
{
    return *(const unsigned int *)A - *(const unsigned int *)B;
}

void UpdateShaderCache()
{
}
