#include <stdlib.h>
#include <string.h>
#include "../../Core/dma.h"
#include "../../../OSWrapper/OS_BASE/OS/OSFile.h"
#include "../../../OSWrapper/OS_BASE/OS/OSMutex.h"
#include "../../../OSWrapper/OS_BASE/OS/OSSemaphore.h"
#include "../../../OSWrapper/OS_BASE/OS/OSThread.h"

// defined in RWMBR/SDK/src/texdb/batexdb_runtime.cpp (which header declared them is unknown)
void StartTexdbThread();
void StopTexdbThread();

char gCdImageNames[32][64];

static int gNumChannels;

typedef struct
{
    unsigned int posn;
    unsigned int size;
    void *pBuffer;
    char dmaToEE;
    char sync;
    char loading;
    int error;
    OSSemaphore semaphore;
    OSMutex mutex;
    OSFile hImgFile;
} CdStreamReadInfo;

// A ring buffer of channel ids waiting for the stream thread; one slot more than the channels, so first == last
// always means empty
typedef struct
{
    int *pMem;
    int first;
    int last;
    int size;
} Queue;

static OSFile gImgHandleArray[32];
static OSThreadHandle cdThread;
OSSemaphore cdSemaphore;
static CdStreamReadInfo *gpReadInfo;
static Queue gChannelRequestQ;
static int lastPosnRead;

unsigned int CdStreamThread(void *data);

void CdStreamInitThread()
{
    {
        int i;

        for (i = 0; i < gNumChannels; i++)
        {
            gpReadInfo[i].semaphore = OS_SemaphoreCreate();
            gpReadInfo[i].mutex = OS_MutexCreate(NULL);
            if (gpReadInfo[i].semaphore == NULL || gpReadInfo[i].mutex == NULL)
                return;
        }
    }

    gChannelRequestQ.pMem = (int *)malloc(sizeof(int) * (gNumChannels + 1));
    memset(gChannelRequestQ.pMem, 0, sizeof(int) * (gNumChannels + 1));
    gChannelRequestQ.first = 0;
    gChannelRequestQ.last = 0;
    gChannelRequestQ.size = gNumChannels + 1;

    cdSemaphore = OS_SemaphoreCreate();
    if (cdSemaphore == NULL)
        return;

    // the priority is passed as 3 (one past OSTP_HIGH); how the source spelled it is unconfirmed
    cdThread = OS_ThreadLaunch(CdStreamThread, NULL, 3, "CdStream", 0, (OSThreadPriority)3);
    if (cdThread == NULL)
        return;

    StartTexdbThread();
}

void CdStreamInit(int numChannels)
{
    char *pTempBuffer;
    int rt;

    {
        int i;

        for (i = 0; i < 32; i++)
        {
            gImgHandleArray[i] = NULL;
            gCdImageNames[i][0] = '\0';
        }
    }

    gNumChannels = numChannels;

    gpReadInfo = (CdStreamReadInfo *)malloc(sizeof(CdStreamReadInfo) * numChannels);
    memset(gpReadInfo, 0, sizeof(CdStreamReadInfo) * numChannels);

    CdStreamInitThread();
}

int32 GetGTA3ImgSize()
{
    return OS_FileSize(gImgHandleArray[0]);
}

void CdStreamShutdown()
{
    free(gChannelRequestQ.pMem);
    OS_SemaphoreDelete(cdSemaphore);
    OS_ThreadClose(cdThread);
    StopTexdbThread();

    {
        int i;

        for (i = 0; i < gNumChannels; i++)
        {
            OS_SemaphoreDelete(gpReadInfo[i].semaphore);
            OS_MutexDelete(gpReadInfo[i].mutex);
            gpReadInfo[i].semaphore = NULL;
        }
    }

    free(gpReadInfo);
}

void AddToQueue(Queue *pQ, int value);

// Queue a read on channel cid. posn holds the image (the CdStreamOpen handle) in its top 8 bits and the start
// sector in the low 24; posn and size count 2048-byte sectors. Returns 0 if the channel is still busy
int CdStreamRead(int cid, void *pBuffer, unsigned int posn, unsigned int size)
{
    volatile CdStreamReadInfo *pReadInfo = &gpReadInfo[cid];
    int rtn;

    lastPosnRead = posn + size;

    OSFile hFile = gImgHandleArray[posn >> 24];
    posn &= 0xffffff;

    pReadInfo->hImgFile = hFile;

    if (pReadInfo->size || pReadInfo->loading)
        return 0;

    pReadInfo->error = 0;
    pReadInfo->posn = posn;
    pReadInfo->size = size;
    pReadInfo->pBuffer = pBuffer;
    pReadInfo->sync = false;

    AddToQueue(&gChannelRequestQ, cid);

    OS_SemaphorePost(cdSemaphore);
    return 1;
}

// 255 while the thread is reading, 250 while queued, else the last read's error once (254 for a failed read), 0 when
// idle
int CdStreamGetStatus(int cid)
{
    volatile CdStreamReadInfo *pReadInfo = &gpReadInfo[cid];
    int error;

    if (pReadInfo->loading)
        return 255;

    if (pReadInfo->size)
        return 250;

    if (pReadInfo->error)
    {
        error = pReadInfo->error;
        pReadInfo->error = 0;
        return error;
    }

    return 0;
}

int CdStreamGetLastPosn()
{
    return lastPosnRead;
}

// Wait for the channel's read to finish (the stream thread posts its semaphore when sync is set) and return its
// error
int CdStreamSync(int cid)
{
    volatile CdStreamReadInfo *pReadInfo = &gpReadInfo[cid];

    OS_MutexObtain(pReadInfo->mutex);

    if (pReadInfo->size == 0)
    {
        pReadInfo->loading = false;
        OS_MutexRelease(pReadInfo->mutex);
        return pReadInfo->error;
    }

    pReadInfo->sync = true;
    OS_MutexRelease(pReadInfo->mutex);
    OS_SemaphoreWait(pReadInfo->semaphore);

    pReadInfo->loading = false;
    return pReadInfo->error;
}

void AddToQueue(Queue *pQ, int value)
{
    pQ->pMem[pQ->last] = value;
    pQ->last = (pQ->last + 1) % pQ->size;
}

int GetFirstInQueue(Queue *pQ)
{
    int value;

    if (pQ->first == pQ->last)
        return -1;

    value = pQ->pMem[pQ->first];
    return value;
}

void RemoveFirstInQueue(Queue *pQ)
{
    if (pQ->first == pQ->last)
        return;

    pQ->first = (pQ->first + 1) % pQ->size;
}

unsigned int CdStreamThread(void *data)
{
    volatile CdStreamReadInfo *pReadInfo;
    unsigned long BytesRead;
    int rtn;
    int i;

    while (true)
    {
        OS_SemaphoreWait(cdSemaphore);

        i = GetFirstInQueue(&gChannelRequestQ);
        pReadInfo = &gpReadInfo[i];
        pReadInfo->loading = true;

        if (pReadInfo->error == 0)
        {
            OS_FileSetPosition(pReadInfo->hImgFile, pReadInfo->posn * 2048);
            OSFileError err = OS_FileRead(pReadInfo->hImgFile, pReadInfo->pBuffer, pReadInfo->size * 2048);

            if (err == OSFE_NoError)
                pReadInfo->error = 0;
            else
                pReadInfo->error = 254;
        }

        RemoveFirstInQueue(&gChannelRequestQ);

        OS_MutexObtain(pReadInfo->mutex);
        pReadInfo->size = 0;
        if (pReadInfo->sync)
            OS_SemaphorePost(pReadInfo->semaphore);
        pReadInfo->loading = false;
        OS_MutexRelease(pReadInfo->mutex);
    }
}

void CdStreamRemoveImages()
{
    {
        int i;

        for (i = 0; i < gNumChannels; i++)
            CdStreamSync(i);
    }
}

void CdStreamSuspend()
{
}

void CdStreamResume()
{
}

int CdStreamOpen(const char *pFilename, bool bUseHardDrive)
{
    int i;

    for (i = 0; i < 32; i++)
    {
        if (gImgHandleArray[i] == NULL)
            break;
    }

    // original bug: with all 32 slots in use, i is 32 and this writes past the end of gImgHandleArray
    OSFileError err = OS_FileOpen(OSFDA_Storage, &gImgHandleArray[i], pFilename, OSFAT_Read);

    if (gImgHandleArray[i] == NULL)
        return 0;

    strcpy(gCdImageNames[i], pFilename);

    // the handle is the image's index in the top 8 bits of a stream position
    return i << 24;
}

bool CdStreamClose(int32 image)
{
    int i = image >> 24;

    if (gImgHandleArray[i] == NULL)
        return false;

    OS_FileClose(gImgHandleArray[i]);
    gImgHandleArray[i] = NULL;
    gCdImageNames[i][0] = '\0';

    return true;
}
