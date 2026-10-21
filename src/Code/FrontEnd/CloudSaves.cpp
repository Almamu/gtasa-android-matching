#include "CloudSaves.h"
#include "Telemetry.h"
#include "../SaveLoad/GenericGameStorage.h"
#include "../SaveLoad/pcsave.h"
#include "../../OSWrapper/OS_BASE/OS/OSFile.h"
#include "../../OSWrapper/OS_BASE/OS/OSTime.h"
#include <string.h>

bool IsSCSignedIn();
bool OS_ServiceAppCommand(const char *cmd, const char *args);
void SetupDataDownload();
void *AND_GetJNIFunc();
typedef void *(*JNIEnvFuncType)();
void SetJNEEnvFunc(JNIEnvFuncType func);
int OS_GetDeviceInfo(int index);
extern bool hasTouchScreen;

bool TempSignIn;
int NextCheckTime;

bool IsSCCloudAvailable()
{
    if (NextCheckTime + 5000 < OS_TimeMS())
    {
        TempSignIn = IsSCSignedIn();

        NextCheckTime = OS_TimeMS();
    }
    return TempSignIn;
}

bool IsSCCloudFree()
{
    return cloudGetBufferPtr() == NULL;
}

void SaveSCCloudGameToDisk(int SlotNum, void *pSaveData, int nBytes)
{
    if (nBytes > 0)
    {
        char saveFilename[128];
        PcSaveHelper.GenerateGameFilename(SlotNum + 6, saveFilename);

        OSFile saveFile;
        if (OS_FileOpen(OSFDA_User, &saveFile, saveFilename, OSFAT_Write) == OSFE_NoError)
        {
            OS_FileWrite(saveFile, pSaveData, nBytes);
            OS_FileClose(saveFile);
        }
    }
}

int CloudSaveState;

void UpdateCloudSaves()
{
    static long long lastUpdateCheck;

    if (getUnixTime() >= lastUpdateCheck + 30)
    {
        if (IsSCCloudAvailable() && IsSCCloudFree() && CloudSaveState == 9)
        {
            CloudSaveState = 1;
            lastUpdateCheck = getUnixTime();
        }
    }
}

cloudMod myCloudSaves[2];
const char *cloudFilename[2] = {"SaveGame0.save", "SaveGame1.save"};

void WriteCloudInfo()
{
    OSFile outFile;
    OSFileError err = OS_FileOpen(OSFDA_User, &outFile, "gtacloudsave.set", OSFAT_Write);
    if (err == OSFE_NoError)
    {
        OS_FileWrite(outFile, myCloudSaves, sizeof(myCloudSaves));
        OS_FileClose(outFile);
    }
}

bool isWatching;

void AddSCCloudWatch()
{
    static bool firstTime;

    if (!firstTime)
    {
        firstTime = true;

        OSFile inFile;
        OSFileError err = OS_FileOpen(OSFDA_User, &inFile, "gtacloudsave.set", OSFAT_Read);
        if (err == OSFE_NoError)
        {
            OS_FileRead(inFile, myCloudSaves, sizeof(myCloudSaves));
            OS_FileClose(inFile);
        }

        if (CGenericGameStorage::GetSlot(6))
            memset(&myCloudSaves[0], 0, sizeof(cloudMod));
        if (CGenericGameStorage::GetSlot(7))
            memset(&myCloudSaves[1], 0, sizeof(cloudMod));
    }

    if (!isWatching)
    {
        isWatching = true;
        cloudModAddWatch(cloudFilename[0]);
        cloudModAddWatch(cloudFilename[1]);
    }
}

bool NewSCCloudSaveAvailable(int SlotNum)
{
    cloudMod *pMod = cloudModFind(cloudFilename[SlotNum]);
    if (pMod && (pMod->IsModified || (pMod->Date[0] && strcmp(pMod->Date, myCloudSaves[SlotNum].Date))))
    {
        if (CloudSaveState == 9)
        {
            CloudSaveState = SlotNum == 0 ? 1 : 5;

            cloudModReset(cloudFilename[SlotNum]);
        }
    }

    return false;
}

void SaveGameToSCCloud(int SlotNum, const char *saveGameData, int filesize)
{
    cloudStartUpload(cloudFilename[SlotNum], "multipart/form-data", saveGameData, filesize);
}

void OS_ApplicationPreinit()
{
    if (OS_ServiceAppCommand("IsAmazonBuild", "") == true)
        SetupDataDownload();

    SetJNEEnvFunc((JNIEnvFuncType)AND_GetJNIFunc());

    hasTouchScreen = OS_GetDeviceInfo(1) != 0;
}

void SCCloudSaveStateUpdate()
{
    if (IsSCCloudAvailable())
    {
        scmainUpdate();

        unsigned int lastTime;
        int currentSaveCheck;

        switch (CloudSaveState)
        {
        case 0:
            CloudSaveState = 1;
            break;
        case 1:
            if (cloudStartDownload(cloudFilename[0]) == true)
                CloudSaveState = 2;
            break;
        case 2:
            if (!cloudIsBusy())
            {
                if (cloudGetBufferPtr())
                {
                    void *data = cloudGetBufferPtr();
                    int length = cloudGetBufferLen();
                    SaveSCCloudGameToDisk(0, data, length);
                    cloudGetFree();
                    cloudStartCheckMod(cloudFilename[0]);
                    CloudSaveState = 4;
                }
                else
                {
                    CloudSaveState = 9;
                }
            }
            break;
        case 3:
            if (!cloudIsBusy())
            {
                cloudStartCheckMod(cloudFilename[0]);
                CloudSaveState = 4;
            }
            break;
        case 4:
            if (!cloudIsBusy())
            {
                cloudMod *find = cloudModFind(cloudFilename[0]);
                if (find)
                {
                    memcpy(&myCloudSaves[0], find, sizeof(cloudMod));
                    WriteCloudInfo();
                    PcSaveHelper.PopulateSlotInfo();
                }

                CloudSaveState = 5;
            }
            break;
        case 5:
            if (cloudStartDownload(cloudFilename[1]) == true)
                CloudSaveState = 6;
            break;
        case 6:
            if (!cloudIsBusy())
            {
                if (cloudGetBufferPtr())
                {
                    void *data = cloudGetBufferPtr();
                    int length = cloudGetBufferLen();
                    SaveSCCloudGameToDisk(1, data, length);
                    cloudGetFree();
                    cloudStartCheckMod(cloudFilename[1]);
                    CloudSaveState = 8;
                }
                else
                {
                    CloudSaveState = 9;
                }
            }
            break;
        case 7:
            if (!cloudIsBusy())
            {
                cloudStartCheckMod(cloudFilename[1]);
                CloudSaveState = 8;
            }
            break;
        case 8:
            if (!cloudIsBusy())
            {
                cloudMod *find = cloudModFind(cloudFilename[1]);
                if (find)
                {
                    memcpy(&myCloudSaves[1], find, sizeof(cloudMod));
                    WriteCloudInfo();
                    PcSaveHelper.PopulateSlotInfo();
                }

                CloudSaveState = 9;
            }
            break;
        }
    }
}
