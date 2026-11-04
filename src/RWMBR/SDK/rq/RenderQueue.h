// Partial: declarations are added as decompiled units need them.
#pragma once

#include <string.h>
#include "../../../OSWrapper/arch64define.h"
#include "../../../OSWrapper/OS_BASE/OS/OSMutex.h"
#include "RQEnums.h"

enum RQCommand
{
    rqVertexBufferSelect,
    rqVertexBufferCreate,
    rqVertexBufferUpdate,
    rqVertexBufferCPU,
    rqVertexBufferDelete,
    rqIndexBufferSelect,
    rqIndexBufferCreate,
    rqIndexBufferUpdate,
    rqIndexBufferCPU,
    rqIndexBufferDelete,
    rqVertexStateCreate,
    rqVertexStateApply,
    rqVertexStateDelete,
    rqSetVertexDescription,
    rqDrawIndexed,
    rqDrawNonIndexed,
    rqBuildShader,
    rqSelectShader,
    rqDeleteShader,
    rqInitTexture,
    rqTextureMipMode,
    rqTextureWrap,
    rqTextureMip,
    rqTextureAniso,
    rqSelectTexture,
    rqDeleteTexture,
    rqTargetCreate,
    rqTargetSelect,
    rqTargetDelete,
    rqTargetViewport,
    rqTargetClear,
    rqTargetScissor,
    rqEnableDepthRead,
    rqEnableDepthWrite,
    rqEnableBlend,
    rqBlendFunc,
    rqDepthFunc,
    rqSetCull,
    rqDisableCull,
    rqSetAlphaTest,
    rqSetZBias,
    rqSetWindingOrder,
    rqFree,
    rqCopy,
    rqInit,
    rqReadPixels,
    rqSwapBuffers,
    rqDebugMarker,
    rqShutdown,
    rqCleanup,
    RQC_MAX,
};

typedef void (*RQCommandFunction)(char *&);

struct RenderQueue
{
    RQCommandFunction commands[50];
    int commandSizes[50];
    const char *commandNames[50];
    bool multiThread;
    bool useMutex;
    OSMutex commandMutex;
    char *queueStart;
    char *queueEnd;
    char *renderPointer;
    bool flushQueue;
    bool finishQueue;
    char *mainPointer;
    char *mainWorkPointer;
    RQCommand curQueueingCommand;
    RenderQueue();
    ~RenderQueue();
    char *ProcessCommand(char *curPointer);
    bool Process();
    void Reset();
    void Flush();
    void Finish();
    void ApplyQueued()
    {
        if (useMutex)
            OS_MutexObtain(commandMutex);

        __sync_fetch_and_add((s_native *)&mainPointer, mainWorkPointer - mainPointer);

        if (useMutex)
            OS_MutexRelease(commandMutex);

        if (!multiThread)
            Process();

        if (mainPointer + 1024 > queueEnd)
            Flush();
    }
    void QueueCommand(RQCommand cmd)
    {
        curQueueingCommand = cmd;
        *(RQCommand *)mainWorkPointer = cmd;
        mainWorkPointer += sizeof(RQCommand);
    }
    void QueueDataAligned(const void *data, unsigned int bytes)
    {
        mainWorkPointer = (char *)(((u_native)mainWorkPointer + 3) & ~3);
        memcpy(mainWorkPointer, data, bytes);
        mainWorkPointer += (bytes & 3) ? (bytes + 3) & ~3 : bytes;
    }
    // to a pointer's size: +3 on armv7, +7 on arm64
    void QueueAlign()
    {
        mainWorkPointer = (char *)(((u_native)mainWorkPointer + sizeof(void *) - 1) & ~(sizeof(void *) - 1));
    }
    // keeps the queue word-aligned: QueueImmCPUData queues byte sizes that aren't multiples of 4 back to back
    void QueueData(const void *data, unsigned int bytes)
    {
        memcpy(mainWorkPointer, data, bytes);
        mainWorkPointer += (bytes + sizeof(unsigned int) - 1) & ~(sizeof(unsigned int) - 1);
    }
    void PrepareFor(unsigned int size)
    {
        if (!HasFree(size))
            Flush();
    }
    bool HasFree(unsigned int size) { return mainPointer + size + sizeof(void *) - 1 <= queueEnd; }
    static void Initialize();
    static void Kill();
};

// defined in RenderQueue.cpp
extern RenderQueue *renderQueue;

// defined in RenderQueue.cpp
void RQ_CheckThread();

template <typename T>
inline T RQMax(T a, T b)
{
    return a > b ? a : b;
}

// defined in es2/RQES2Misc.cpp
extern "C" bool RQCaps[RQC_MAXCAP];

inline bool RQIsPowerOf2(unsigned int val)
{
    return (val & (val - 1)) == 0;
}

inline bool RQHasCap(RQCapability cap)
{
    return RQCaps[cap];
}

template <typename T>
inline T RQ_PopFromQueue(char *&data)
{
    T ret;
    memcpy(&ret, data, sizeof(T));
    data += sizeof(T);
    return ret;
}

template <typename T>
inline T RQ_PopFromQueueAligned(char *&data)
{
    data = (char *)(((u_native)data + 3) & ~3);
    return RQ_PopFromQueue<T>(data);
}

template <typename T>
inline T RQMin(T a, T b)
{
    return a < b ? a : b;
}

template <typename T>
inline const T *RQ_GetFromQueue(char *&data)
{
    const T *ret = (const T *)data;
    data += sizeof(T);
    return ret;
}

inline const char *RQ_GetDataQueue(char *&data, unsigned int size)
{
    const char *ret = (const char *)(((u_native)data + 3) & ~3);
    if (size & 3)
        size = (size + 3) & ~3;
    data = (char *)ret + size;
    return ret;
}
