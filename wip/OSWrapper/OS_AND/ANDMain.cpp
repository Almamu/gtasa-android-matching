// OSWrapper/OS_AND/ANDMain.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).
#include <stdint.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_event/nv_event.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_util/nv_util.h"
#include <nv_shader/nv_shader.h>
#include "OSWrapper/OS_AND/BUILD/jnilibs/war_media/war_media.h"
#include "OSWrapper/OS_BASE/LIB/LIBInput.h"
#include "OSWrapper/OS_BASE/OS/OSEvent.h"
#include "OSWrapper/OS_BASE/OS/OSMutex.h"
#include "OSWrapper/OS_BASE/OS/OSSystem.h"

// defined in other files of the unity build; where the original declared them is unknown
void AND_KeyboardEvent(bool pressed, int keyCode, int metaState, bool forceHandle);
void AND_TouchEvent(int actionType, int trackNum, int x, int y);
void AND_GamepadUpdateAccelerometer(float x, float y, float z);
void AND_KeyboardInitialize();
void AND_GamepadInitialize();
void AND_GamepadUpdate();
void AND_TimeInitialize();
double OS_TimeAccurate();
void AND_ThreadInitialize();
void AND_ThreadCleanup();
void AND_FileInitialize();
void AND_FileUpdate(double deltaTime);
void AND_FileCleanup();
void AND_SystemInitialize();
void AND_BillingInit();
void AND_BillingUpdate(bool force);
void AND_BillingShutdown();
void AND_GameServiceInit();
void AND_GameServiceShutdown();
bool OS_ServiceIsNetworkAvailable();
bool OS_ServiceIsWifiAvailable();
extern bool DoInitGraphics;

// defined in the game (Code/win/osw.cpp, Code/FrontEnd/CloudSaves.cpp)
void OS_ApplicationPreinit();
bool OS_ApplicationInitialize(int argc, const char **argv);
bool OS_ApplicationStartup(int width, int height, int argc, const char **argv);
bool OS_ApplicationTick(float delta);

bool isLowMemoryDevice;
int windowSize[2] = {1024, 600};
int AND_bufferSwaps;
int HasTimeError;
bool ShowTimeErrors;

bool AND_AppInitialized;
bool AND_AppStarted;

int WasAndroidPaused;

unsigned int OS_ScreenGetWidth()
{
    return windowSize[0];
}

unsigned int OS_ScreenGetHeight()
{
    return windowSize[1];
}

void OS_ScreenSetResolution(unsigned int width, unsigned int height)
{
}

void OS_SystemSet(OSDeviceChip chip, OSDeviceForm form, OSDefinedDevice device)
{
}

void OS_SystemSetEmulatorTitle(const char *title)
{
}

void OS_SystemAcceptFiles()
{
}

void OS_ScreenSetRefresh(unsigned int rate)
{
}

OSMutex AndroidEGLContext;

void OS_ThreadMakeCurrent()
{
    OS_MutexObtain(AndroidEGLContext);
    NVEventEGLMakeCurrent();
}

void OS_ThreadUnmakeCurrent()
{
    NVEventEGLUnmakeCurrent();
    OS_MutexRelease(AndroidEGLContext);
}

void OS_ScreenSwapBuffers()
{
    AND_bufferSwaps++;
    NVEventEGLSwapBuffers();
    LIB_InputUpdate(0);
}

bool IsInitGraphics;

bool initGraphics()
{
    if (AndroidEGLContext == NULL)
        AndroidEGLContext = OS_MutexCreate("EGLContext");
    if (NVEventEGLInit())
        IsInitGraphics = true;
    return true;
}

int32_t NVEventAppInit(int32_t argc, char **argv)
{
    nv_shader_init();
    NvUtilInit();
    return 0;
}

int IsAndroidPaused = 1;
int IsAndroidInMultiplayer;

bool AndroidResume;

bool ProcessEvents(bool hasInput)
{
    NVEvent ev;
    while (NVEventGetNextEvent(&ev, (IsAndroidPaused && !IsAndroidInMultiplayer) ? -1 : 0))
    {
        switch (ev.m_type)
        {
        case NV_EVENT_WINDOW_SIZE:
            windowSize[0] = ev.m_data.m_size.m_w;
            windowSize[1] = ev.m_data.m_size.m_h;
            break;
        case NV_EVENT_KEY:
            AND_KeyboardEvent(ev.m_data.m_key.m_action == NV_KEYACTION_DOWN, ev.m_data.m_key.m_code,
                              ev.m_data.m_key.metaState, false);
            break;
        // FAKEMATCH: the line table puts this case after NV_EVENT_ACCEL (lines 219-275, after 210); here, the
        // literal pool (the hoisted windowSize GOT load) only comes out in the original's order with it second or
        // third. In line order, tried without success: NV_EVENT_QUIT and default at every position, an if/else-if
        // chain instead of the switch, the swap condition as one if or with !x/(int) casts, a loop for lastX/lastY
        case NV_EVENT_MULTITOUCH:
        {
            int pAction[2];
            static int lastAction[2] = {NV_MULTITOUCH_UP, NV_MULTITOUCH_UP};
            static int lastX[2];
            static int lastY[2];
            pAction[0] = ev.m_data.m_multi.m_action & NV_MULTITOUCH_ACTION_MASK;
            pAction[1] = ev.m_data.m_multi.m_action >> NV_MULTITOUCH_POINTER_SHIFT;
            int x[2];
            int y[2];
            x[0] = ev.m_data.m_multi.m_x1;
            y[0] = ev.m_data.m_multi.m_y1;
            x[1] = ev.m_data.m_multi.m_x2;
            y[1] = ev.m_data.m_multi.m_y2;
            // a second pointer lifted at the first one's position: the first pointer is the one that went up
            if (x[1] == 0 && y[1] == 0 && (lastX[1] != 0 || lastY[1] != 0))
            {
                if (abs(lastX[1] - x[0]) + abs(lastY[1] - y[0]) < OS_ScreenGetWidth() / 10)
                {
                    pAction[1] = pAction[0];
                    x[1] = x[0];
                    y[1] = y[0];
                    pAction[0] = NV_MULTITOUCH_UP;
                    x[0] = 0;
                    y[0] = 0;
                }
            }
            for (int i = 0; i < 2; i++)
            {
                if (lastAction[i] == pAction[i] && pAction[i] == NV_MULTITOUCH_UP)
                    continue;
                switch (pAction[i])
                {
                case NV_MULTITOUCH_DOWN:
                    AND_TouchEvent(2, i, x[i], y[i]);
                    break;
                case NV_MULTITOUCH_MOVE:
                    if (lastAction[i] != NV_MULTITOUCH_DOWN && lastAction[i] != NV_MULTITOUCH_MOVE)
                    {
                        pAction[i] = NV_MULTITOUCH_DOWN;
                        AND_TouchEvent(2, i, x[i], y[i]);
                    }
                    else
                        AND_TouchEvent(3, i, x[i], y[i]);
                    break;
                case NV_MULTITOUCH_CANCEL:
                    AND_TouchEvent(4, i, x[i], y[i]);
                    break;
                case NV_MULTITOUCH_UP:
                    if (x[i] == 0 && y[i] == 0)
                    {
                        x[i] = lastX[i];
                        y[i] = lastY[i];
                    }
                    AND_TouchEvent(1, i, x[i], y[i]);
                    break;
                }
                lastAction[i] = pAction[i];
            }
            lastX[0] = x[0];
            lastY[0] = y[0];
            lastX[1] = x[1];
            lastY[1] = y[1];
            break;
        }
        case NV_EVENT_RESUME:
            if (IsAndroidPaused)
            {
                initGraphics();
                OS_ApplicationEvent(OSET_Resume, NULL);
                IsAndroidPaused = 0;
            }
            break;
        case NV_EVENT_PAUSE:
            if (!IsAndroidPaused)
                OS_ApplicationEvent(OSET_Pause, NULL);
            IsAndroidPaused = 1;
            WasAndroidPaused = 1;
            break;
        case NV_EVENT_ACCEL:
            AND_GamepadUpdateAccelerometer(ev.m_data.m_accel.m_x, ev.m_data.m_accel.m_y, ev.m_data.m_accel.m_z);
            break;
        case NV_EVENT_QUIT:
            return true;
        case NV_EVENT_LOMEM:
            OS_ApplicationEvent(OSET_LowMemory, NULL);
            break;
        default:
            break;
        }
    }
    return false;
}

int AndroidPaused()
{
    return IsAndroidPaused;
}

void SetAndroidPaused(int value)
{
    IsAndroidPaused = value;
}

void AndroidPause()
{
    IsAndroidPaused = 1;
}

// TODO: matches (1520 bytes) only when AND_FileUpdate (ANDFile.cpp) isn't inlined here: the original calls it, and
// ours inlines it (that draft's AND_FileUpdate still differs, registers swapped at +0x3a: its source shape, and with
// it its inline cost, isn't the original's yet). Checked by declaring AND_FileUpdate noinline in a scratch unity
int32_t NVEventAppMain(int32_t argc, char **argv)
{
    bool quit = false;
    bool OSQuit = false;

    OS_ApplicationPreinit();

    AND_KeyboardInitialize();
    AND_GamepadInitialize();
    AND_TimeInitialize();
    AND_ThreadInitialize();
    AND_FileInitialize();

    if (DoInitGraphics)
        initGraphics();

    while ((!IsInitGraphics && !quit) || IsAndroidPaused)
    {
        static int iter = 0;
        iter++;

        quit = ProcessEvents(false);
    }

    OS_ThreadMakeCurrent();

    AND_SystemInitialize();

    int val = AND_DeviceType();
    int procs = (val >> 1) & 1;
    int mem = val >> 6;

    isLowMemoryDevice = mem < 250 || procs == 0;

    AND_BillingInit();
    AND_GameServiceInit();

    if (OS_ApplicationInitialize(argc, (const char **)argv))
    {
        AND_AppInitialized = true;

        OSNetworkConnection state = OSNC_None;
        if (OS_ServiceIsWifiAvailable())
            state = OSNC_Wifi;
        else if (OS_ServiceIsNetworkAvailable())
            state = OSNC_WWAN;

        OS_ApplicationEvent(OSET_NetworkChanged, &state);

        OS_ThreadUnmakeCurrent();

        if (!OS_ApplicationStartup(windowSize[0], windowSize[1], argc, (const char **)argv))
        {
            OS_ApplicationEvent(OSET_RequestExit, NULL);
            return 0;
        }

        AND_AppStarted = true;

        double base_time;
        {
            struct timeval tv;
            gettimeofday(&tv, NULL);
            base_time = tv.tv_sec + tv.tv_usec / 1000000.0;
        }

        while (!quit && !OSQuit)
        {
            quit = ProcessEvents(false);

            while (IsAndroidPaused && !IsAndroidInMultiplayer && !quit)
            {
                quit = ProcessEvents(false);
                usleep(25000);
            }

            double current_time = OS_TimeAccurate();

            double DeltaTime = current_time - base_time;

            OSQuit = !OS_ApplicationTick(DeltaTime);

            AND_GamepadUpdate();
            AND_FileUpdate(DeltaTime);
            AND_BillingUpdate(false);

            base_time = current_time;
        }

        OS_ApplicationEvent(OSET_RequestExit, NULL);

        AND_ThreadCleanup();
        AND_BillingShutdown();
        AND_GameServiceShutdown();
        AND_FileCleanup();
    }

    return 0;
}

bool curWakeLock = true;

void OS_ScreenSetWakeLock(bool enabled)
{
    if (enabled == curWakeLock)
        return;
    curWakeLock = enabled;
    AND_ScreenSetWakeLock(enabled);
}

bool OS_SystemCheckPause(int sleepTime)
{
    if (IsAndroidPaused && !IsAndroidInMultiplayer)
    {
        if (sleepTime >= 0)
        {
            usleep(sleepTime);
            return IsAndroidPaused != 0;
        }
        while (IsAndroidPaused && !IsAndroidInMultiplayer)
            usleep(100000);
    }
    return false;
}

void OS_SetIsMultiplayer(int value)
{
    IsAndroidInMultiplayer = value;
}
