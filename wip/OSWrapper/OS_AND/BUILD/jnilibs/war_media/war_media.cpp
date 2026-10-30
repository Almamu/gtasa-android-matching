// OSWrapper/OS_AND/BUILD/jnilibs/war_media/war_media.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).
// s_event_globalThiz is nv_event.cpp's static (included before this file in the unity build); the DWARF shows
// which functions go through war_gamepad.cpp's GetThiz() instead (its inlined copies' call lines).
#include <jni.h>
#include <stdlib.h>
#include <string.h>
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_thread/nv_thread.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/war_gamepad/war_gamepad.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/war_media/war_media.h"
#include "OSWrapper/OS_BASE/OS/OSEvent.h"

extern bool AND_AppInitialized;

jmethodID s_PlayMovie;
jmethodID s_PlayMovieInFile;
jmethodID s_PlayMovieInWindow;
jmethodID s_StopMovie;
jmethodID s_MovieIsSkippable;
jmethodID s_IsMoviePlaying;
jmethodID s_DeleteFile;
jmethodID s_FileRename;
jmethodID s_GetDeviceLocale;
jmethodID s_GetDeviceType;
jmethodID s_GetDeviceInfo;
jmethodID s_GetAndroidBuildinfo;
jmethodID s_GetDeviceID;
jmethodID s_FileGetArchiveName;
jmethodID s_IsAppInstalled;
jmethodID s_OpenLink;
jmethodID s_LoadAllGamesFromCloud;
jmethodID s_LoadGameFromCloud;
jmethodID s_SaveGameToCloud;
jmethodID s_IsCloudAvailable;
jmethodID s_NewCloudSaveAvailable;
jmethodID s_MovieKeepAspectRatio;
jmethodID s_MovieSetText;
jmethodID s_MovieDisplayText;
jmethodID s_MovieTextScale;
jmethodID s_MovieClearText;
jmethodID s_GetSpecialBuildType;
jmethodID s_SendStatEvent;
jmethodID s_SendStatEventParam;
jmethodID s_SendTimedStatEventEnd;
jmethodID s_getTotalMemory;
jmethodID s_getLowThreshhold;
jmethodID s_getAvailableMemory;
jmethodID s_getScreenWidthInches;
jmethodID s_GetAppId;
jmethodID s_ScreenSetWakeLock;
jmethodID s_ServiceAppCommand;
jmethodID s_ServiceAppCommandValue;
jmethodID s_ServiceAppCommandInt;
jmethodID s_IsNetworkAvailable;
jmethodID s_IsWifiAvailable;
jmethodID s_IsTV;
jmethodID s_CreateTextBox;
jmethodID s_ConvertToBitmap;
jmethodID s_VibratePhone;
jmethodID s_VibratePhoneEffect;

void *AND_GetJNIFunc()
{
    return (void *)NVThreadGetCurrentJNIEnv;
}
void *AND_GetJNI()
{
    return NVThreadGetCurrentJNIEnv();
}
void *AND_GetObj()
{
    return s_event_globalThiz;
}

void AND_MovieInit(JNIEnv *env)
{
    jclass WarMedia = env->FindClass("com/wardrumstudios/utils/WarMedia");
    s_PlayMovie = env->GetMethodID(WarMedia, "PlayMovie", "(Ljava/lang/String;F)V");
    s_PlayMovieInFile = env->GetMethodID(WarMedia, "PlayMovieInFile", "(Ljava/lang/String;FII)V");
    s_PlayMovieInWindow = env->GetMethodID(WarMedia, "PlayMovieInWindow", "(Ljava/lang/String;IIIIFIIIZ)V");
    s_StopMovie = env->GetMethodID(WarMedia, "StopMovie", "()V");
    s_MovieIsSkippable = env->GetMethodID(WarMedia, "MovieSetSkippable", "(Z)V");
    s_IsMoviePlaying = env->GetMethodID(WarMedia, "IsMoviePlaying", "()I");
    s_DeleteFile = env->GetMethodID(WarMedia, "DeleteFile", "(Ljava/lang/String;)Z");
    s_FileRename = env->GetMethodID(WarMedia, "FileRename", "(Ljava/lang/String;Ljava/lang/String;I)Z");
    s_GetDeviceLocale = env->GetMethodID(WarMedia, "GetDeviceLocale", "()I");
    s_GetDeviceType = env->GetMethodID(WarMedia, "GetDeviceType", "()I");
    s_GetDeviceInfo = env->GetMethodID(WarMedia, "GetDeviceInfo", "(I)I");
    s_GetAndroidBuildinfo = env->GetMethodID(WarMedia, "GetAndroidBuildinfo", "(I)Ljava/lang/String;");
    s_GetDeviceID = env->GetMethodID(WarMedia, "OBFU_GetDeviceID", "()Ljava/lang/String;");
    s_FileGetArchiveName = env->GetMethodID(WarMedia, "FileGetArchiveName", "(I)Ljava/lang/String;");
    s_IsAppInstalled = env->GetMethodID(WarMedia, "IsAppInstalled", "(Ljava/lang/String;)Z");
    s_OpenLink = env->GetMethodID(WarMedia, "OpenLink", "(Ljava/lang/String;)V");
    s_LoadAllGamesFromCloud = env->GetMethodID(WarMedia, "LoadAllGamesFromCloud", "()V");
    s_LoadGameFromCloud = env->GetMethodID(WarMedia, "LoadGameFromCloud", "(I[B)Ljava/lang/String;");
    s_SaveGameToCloud = env->GetMethodID(WarMedia, "SaveGameToCloud", "(I[BI)V");
    s_IsCloudAvailable = env->GetMethodID(WarMedia, "IsCloudAvailable", "()Z");
    s_NewCloudSaveAvailable = env->GetMethodID(WarMedia, "NewCloudSaveAvailable", "(I)Z");
    s_MovieKeepAspectRatio = env->GetMethodID(WarMedia, "MovieKeepAspectRatio", "(Z)V");
    s_MovieSetText = env->GetMethodID(WarMedia, "MovieSetText", "(Ljava/lang/String;ZZ)V");
    s_MovieDisplayText = env->GetMethodID(WarMedia, "MovieDisplayText", "(Z)V");
    s_MovieClearText = env->GetMethodID(WarMedia, "MovieClearText", "(Z)V");
    s_MovieTextScale = env->GetMethodID(WarMedia, "MovieSetTextScale", "(I)V");
    s_GetSpecialBuildType = env->GetMethodID(WarMedia, "GetSpecialBuildType", "()I");
    s_SendStatEvent = env->GetMethodID(WarMedia, "SendStatEvent", "(Ljava/lang/String;Z)V");
    s_SendStatEventParam =
        env->GetMethodID(WarMedia, "SendStatEvent", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)V");
    s_SendTimedStatEventEnd = env->GetMethodID(WarMedia, "SendTimedStatEventEnd", "(Ljava/lang/String;)V");
    s_getTotalMemory = env->GetMethodID(WarMedia, "GetTotalMemory", "()I");
    s_getLowThreshhold = env->GetMethodID(WarMedia, "GetLowThreshhold", "()I");
    s_getAvailableMemory = env->GetMethodID(WarMedia, "GetAvailableMemory", "()I");
    s_getScreenWidthInches = env->GetMethodID(WarMedia, "GetScreenWidthInches", "()F");
    s_GetAppId = env->GetMethodID(WarMedia, "GetAppId", "()Ljava/lang/String;");
    s_ScreenSetWakeLock = env->GetMethodID(WarMedia, "ScreenSetWakeLock", "(Z)V");
    s_ServiceAppCommand = env->GetMethodID(WarMedia, "ServiceAppCommand", "(Ljava/lang/String;Ljava/lang/String;)Z");
    s_ServiceAppCommandValue =
        env->GetMethodID(WarMedia, "ServiceAppCommandValue", "(Ljava/lang/String;Ljava/lang/String;)I");
    s_ServiceAppCommandInt = env->GetMethodID(WarMedia, "ServiceAppCommandInt", "(Ljava/lang/String;I)Z");
    s_IsNetworkAvailable = env->GetMethodID(WarMedia, "isNetworkAvailable", "()Z");
    s_IsWifiAvailable = env->GetMethodID(WarMedia, "isWiFiAvailable", "()Z");
    s_IsTV = env->GetMethodID(WarMedia, "isTV", "()Z");
    s_CreateTextBox = env->GetMethodID(WarMedia, "CreateTextBox", "(IIIII)V");
    s_ConvertToBitmap = env->GetMethodID(WarMedia, "ConvertToBitmap", "([BI)Z");
    s_VibratePhone = env->GetMethodID(WarMedia, "VibratePhone", "(I)V");
    s_VibratePhoneEffect = env->GetMethodID(WarMedia, "VibratePhoneEffect", "(I)V");
}

int AND_FileDelete(const char *filename)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jfilename = env->NewStringUTF(filename);
    bool result = env->CallBooleanMethod(GetThiz(), s_DeleteFile, jfilename);
    env->DeleteLocalRef(jfilename);
    return result;
}

int AND_FileRename(const char *oldFilename, const char *newFilename, int overWrite)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jold = env->NewStringUTF(oldFilename);
    jstring jnew = env->NewStringUTF(newFilename);
    bool result = env->CallBooleanMethod(GetThiz(), s_FileRename, jold, jnew);  // overWrite isn't passed
    env->DeleteLocalRef(jold);
    env->DeleteLocalRef(jnew);
    return result;
}

bool AND_IsAppInstalled(const char *app)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring japp = env->NewStringUTF(app);
    bool result = env->CallBooleanMethod(s_event_globalThiz, s_IsAppInstalled, japp);
    env->DeleteLocalRef(japp);
    return result;
}

void AND_OpenLink(const char *link)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jlink = env->NewStringUTF(link);
    env->CallVoidMethod(s_event_globalThiz, s_OpenLink, jlink);
    env->DeleteLocalRef(jlink);
}

char staticAppId[256];

const char *AND_GetAppId()
{
    if (staticAppId[0] == 0)
    {
        JNIEnv *env = NVThreadGetCurrentJNIEnv();
        jstring str = (jstring)env->CallObjectMethod(s_event_globalThiz, s_GetAppId);
        jboolean isCopy;
        const char *chars = env->GetStringUTFChars(str, &isCopy);
        strcpy(staticAppId, chars);
        env->ReleaseStringUTFChars(str, chars);
        env->DeleteLocalRef(str);
    }
    return staticAppId;
}

char *AND_FileGetArchiveName(OSFileArchive type)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring str = (jstring)env->CallObjectMethod(GetThiz(), s_FileGetArchiveName, type);
    if (str == NULL)
        return NULL;
    const char *chars = env->GetStringUTFChars(str, NULL);
    const char *name = strstr(chars, "/Android");
    if (name == NULL)
        name = strstr(chars, "/android");
    if (name == NULL)
        name = chars;
    int length = strlen(name);
    char *result = (char *)malloc(length + 1);
    strncpy(result, name, length);
    env->ReleaseStringUTFChars(str, chars);
    env->DeleteLocalRef(str);
    result[length] = 0;
    return result;
}

void AND_PlayMovie(const char *filename, bool skippable, bool looping, float volume)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jfilename = env->NewStringUTF(filename);
    env->CallVoidMethod(s_event_globalThiz, s_PlayMovieInWindow, jfilename, 0, 0, windowSize[0], windowSize[1], volume,
                        0, 0, looping, false);
    env->DeleteLocalRef(jfilename);
}

void AND_PlayMovie(const char *filename, bool skippable, bool looping, int offset, int length, float volume)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jfilename = env->NewStringUTF(filename);
    env->CallVoidMethod(s_event_globalThiz, s_PlayMovieInWindow, jfilename, 0, 0, windowSize[0], windowSize[1], volume,
                        offset, length, looping, false);
    env->CallVoidMethod(s_event_globalThiz, s_MovieIsSkippable, skippable);
    env->DeleteLocalRef(jfilename);
}

void AND_MoviePlayInWindow(const char *filename, int x, int y, int width, int height, bool skippable, bool looping,
                           int offset, int length, float volume)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jfilename = env->NewStringUTF(filename);
    env->CallVoidMethod(s_event_globalThiz, s_PlayMovieInWindow, jfilename, x, y, width, height, volume, offset, length,
                        looping, true);
    env->CallVoidMethod(s_event_globalThiz, s_MovieIsSkippable, skippable);
    env->DeleteLocalRef(jfilename);
}

void AND_MovieIsSkippable(bool bSkippable)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_MovieIsSkippable, bSkippable);
}

void AND_StopMovie()
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_StopMovie);
}

int AND_IsMoviePlaying()
{
    return NVThreadGetCurrentJNIEnv()->CallIntMethod(s_event_globalThiz, s_IsMoviePlaying);
}

void AND_MovieSetText(const char *text, bool DisplayNow, bool isSubtitle)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jtext = env->NewStringUTF(text);
    env->CallVoidMethod(s_event_globalThiz, s_MovieSetText, jtext, DisplayNow, isSubtitle);
    env->DeleteLocalRef(jtext);
}

void AND_MovieClearText(bool isSubtitle)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_MovieClearText);  // isSubtitle isn't passed
}

void AND_MovieDisplayText(bool disp)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_MovieDisplayText);  // disp isn't passed
}

void AND_MovieTextScale(int textScale)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_MovieTextScale, textScale);
}

int AND_DeviceLocale()
{
    return NVThreadGetCurrentJNIEnv()->CallIntMethod(s_event_globalThiz, s_GetDeviceLocale);
}

int AND_GetDeviceInfo(int index)
{
    return NVThreadGetCurrentJNIEnv()->CallIntMethod(s_event_globalThiz, s_GetDeviceInfo, index);
}

int AND_DeviceType()
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    return env->CallIntMethod(GetThiz(), s_GetDeviceType);
}

char staticBuildinfo[3][256];

const char *AND_GetAndroidBuildinfo(int index)
{
    if (index < 0 || index > 2)
        return "UNKNOWN";
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring str = (jstring)env->CallObjectMethod(s_event_globalThiz, s_GetAndroidBuildinfo, index);
    jboolean isCopy;
    const char *chars = env->GetStringUTFChars(str, &isCopy);
    strcpy(staticBuildinfo[index], chars);
    env->ReleaseStringUTFChars(str, chars);
    env->DeleteLocalRef(str);
    return staticBuildinfo[index];
}

char staticDeviceID[256];

const char *AND_GetDeviceID()
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring str = (jstring)env->CallObjectMethod(s_event_globalThiz, s_GetDeviceID);
    jboolean isCopy;
    const char *chars = env->GetStringUTFChars(str, &isCopy);
    strncpy(staticDeviceID, chars, 128);
    env->ReleaseStringUTFChars(str, chars);
    env->DeleteLocalRef(str);
    return staticDeviceID;
}

int AND_GetSpecialBuildType()
{
    return NVThreadGetCurrentJNIEnv()->CallIntMethod(s_event_globalThiz, s_GetSpecialBuildType);
}

void OS_SendStatEvent(const char *eventId, bool timedEvent)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jeventId = env->NewStringUTF(eventId);
    env->CallVoidMethod(s_event_globalThiz, s_SendStatEvent, jeventId, timedEvent);
    env->DeleteLocalRef(jeventId);
}

void OS_SendTimedStatEventEnd(const char *eventId)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jeventId = env->NewStringUTF(eventId);
    env->CallVoidMethod(s_event_globalThiz, s_SendTimedStatEventEnd, jeventId);
    env->DeleteLocalRef(jeventId);
}

void OS_SendStatEventValue(const char *eventId, const char *pName, const char *pValue, bool timedEvent)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jeventId = env->NewStringUTF(eventId);
    jstring jname = env->NewStringUTF(pName);
    jstring jvalue = env->NewStringUTF(pValue);
    env->CallVoidMethod(s_event_globalThiz, s_SendStatEventParam, jeventId, jname, jvalue, timedEvent);
    env->DeleteLocalRef(jvalue);
    env->DeleteLocalRef(jname);
    env->DeleteLocalRef(jeventId);
}

void OS_SendStatEventFlush()
{
}

bool OS_ServiceAppCommand(const char *cmd, const char *args)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jcmd = env->NewStringUTF(cmd);
    jstring jargs = env->NewStringUTF(args);
    bool result = env->CallBooleanMethod(s_event_globalThiz, s_ServiceAppCommand, jcmd, jargs);
    env->DeleteLocalRef(jcmd);
    env->DeleteLocalRef(jargs);
    return result;
}

int OS_ServiceAppCommandValue(const char *cmd, const char *args)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jcmd = env->NewStringUTF(cmd);
    jstring jargs = env->NewStringUTF(args);
    int result = env->CallIntMethod(s_event_globalThiz, s_ServiceAppCommandValue, jcmd, jargs);
    env->DeleteLocalRef(jcmd);
    env->DeleteLocalRef(jargs);
    return result;
}

bool OS_ServiceAppCommandInt(const char *cmd, int args)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jstring jcmd = env->NewStringUTF(cmd);
    bool result = env->CallBooleanMethod(s_event_globalThiz, s_ServiceAppCommandInt, jcmd, args);
    env->DeleteLocalRef(jcmd);
    return result;
}

void OS_SystemMemoryStats(int *AvailableMemory, int *TotalMemory, int *LowThreashhold)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    int available = env->CallIntMethod(s_event_globalThiz, s_getAvailableMemory);
    if (AvailableMemory)
        *AvailableMemory = available;
    if (TotalMemory)
        *TotalMemory = env->CallIntMethod(s_event_globalThiz, s_getTotalMemory);
    if (LowThreashhold)
        *LowThreashhold = env->CallIntMethod(s_event_globalThiz, s_getLowThreshhold);
}

float OS_ScreenGetInches()
{
    return NVThreadGetCurrentJNIEnv()->CallFloatMethod(s_event_globalThiz, s_getScreenWidthInches);
}

void LoadAllGamesFromCloud()
{
    NVThreadGetCurrentJNIEnv();
}

char *LoadGameFromCloud(unsigned int nIndex, int *pSizeInBytes)
{
    return NULL;
}

void SaveGameToCloud(unsigned int nSaveSlot, const char *pSaveGameData, unsigned int nBytes)
{
}

bool IsCloudAvailable()
{
    return false;
}

bool NewCloudSaveAvailable(int nIndex)
{
    return false;
}

void OS_MovieKeepAspectRatio(bool keep)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_MovieKeepAspectRatio, keep);
}

void AND_ScreenSetWakeLock(bool enabled)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_ScreenSetWakeLock, enabled);
}

bool AND_DeviceIsTV()
{
    return NVThreadGetCurrentJNIEnv()->CallBooleanMethod(s_event_globalThiz, s_IsTV);
}

void AND_CreateTextBox(int id, int x, int y, int x2, int y2)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_CreateTextBox, id, x, y, x2, y2);
}

bool AND_CreateBitmap(char *bytes, int length)
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jbyteArray array = env->NewByteArray(length);
    env->SetByteArrayRegion(array, 0, length, (jbyte *)bytes);
    bool result = env->CallBooleanMethod(s_event_globalThiz, s_ConvertToBitmap, array, length);
    env->DeleteLocalRef(array);
    return result;
}

// the original calls ConvertToBitmap here, not VibratePhone
void AND_VibratePhone(int length)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_ConvertToBitmap, length);
}

void AND_VibratePhoneEffect(int effect)
{
    NVThreadGetCurrentJNIEnv()->CallVoidMethod(s_event_globalThiz, s_VibratePhoneEffect, effect);
}

bool OS_ServiceIsNetworkAvailable()
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    return env->CallBooleanMethod(GetThiz(), s_IsNetworkAvailable);
}

bool OS_ServiceIsWifiAvailable()
{
    JNIEnv *env = NVThreadGetCurrentJNIEnv();
    return env->CallBooleanMethod(GetThiz(), s_IsWifiAvailable);
}

extern "C" void Java_com_wardrumstudios_utils_WarMedia_NativeNotifyNetworkChange(JNIEnv *env, jobject clazz,
                                                                                 int networkState)
{
    if (AND_AppInitialized)
        OS_ApplicationEvent(OSET_NetworkChanged, &networkState);
}
