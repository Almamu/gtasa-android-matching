// OSWrapper/OS_AND/ANDGamepad.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).
#include "OSWrapper/OS_BASE/OS/OSEvent.h"
#include "OSWrapper/OS_BASE/OS/OSGamepad.h"
#include "OSWrapper/OS_BASE/LIB/LIBInput.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/war_gamepad/war_gamepad.h"

float lastGamepadAxis[4][6];
int lastGamepadMask[4];
int lastGamepadType[4] = {-1};
float accelerometerValues[3];

void AND_GamepadInitialize()
{
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 6; j++)
        {
            lastGamepadAxis[i][j] = 0.0f;
        }
    }
}

void AND_GamepadUpdate()
{
    for (int i = 0; i < 4; i++)
    {
        int type = WarGamepad_GetGamepadType(i);
        if (type != lastGamepadType[i])
        {
            OS_GamepadConnectionEventInfo info;
            info.padId = 0;
            info.isConnected = type != -1;
            info.padType = (OSGamepadType)(type != -1 ? type : lastGamepadType[i]);
            lastGamepadType[i] = WarGamepad_GetGamepadType(i);
            OS_ApplicationEvent(OSET_GamepadConnection, &info);
        }
        if (type == -1)
            return;
        int buttons = WarGamepad_GetGamepadButtons(i);
        if (buttons != lastGamepadMask[i])
        {
            int changed = lastGamepadMask[i] ^ buttons;
            OS_GamepadButtonEventInfo info;
            info.padId = i;
            info.padType = (OSGamepadType)lastGamepadType[i];
            for (int b = 0; b < 16; b++)
            {
                if (changed & (1 << b))
                {
                    info.buttonId = b;
                    if (buttons & (1 << b))
                        LIB_InputEvent(OSET_GamepadButtonDown, &info);
                    else
                        LIB_InputEvent(OSET_GamepadButtonUp, &info);
                }
            }
            lastGamepadMask[i] = buttons;
        }
        for (int a = 0; a < 6; a++)
        {
            lastGamepadAxis[i][a] = WarGamepad_GetGamepadAxis(i, a);
        }
    }
}

bool OS_GamepadIsConnected(unsigned int padId, OSGamepadType *setType)
{
    if (lastGamepadType[padId] == -1)
        return false;
    if (setType)
        *setType = (OSGamepadType)lastGamepadType[padId];
    return true;
}

bool OS_GamepadButton(unsigned int padId, unsigned int buttonId)
{
    if (buttonId >= 32 || lastGamepadType[padId] == -1)
        return false;
    return (lastGamepadMask[padId] & (1 << buttonId)) != 0;
}

float OS_GamepadAxis(unsigned int padId, unsigned int axisId)
{
    axisId -= 64;
    if (axisId >= 6 || lastGamepadType[padId] == -1)
        return 0.0f;
    return lastGamepadAxis[padId][axisId];
}

// TODO: 4 bytes longer than the original: it keeps x in a register across the second track call and spills y, ours the other way
// round (tried an early return, a result variable, &/* instead of &&).
bool OS_GamepadTouchpad(unsigned int padId, unsigned int touchId, float *x, float *y)
{
    if (touchId < 2 && lastGamepadType[padId] == OSGT_XperiaPlay)
    {
        int gamePadX, gamePadY;
        WarGamepad_GetGamepadTrack(padId, touchId, &gamePadX, &gamePadY);

        *x = gamePadX;
        *y = gamePadY;

        return *x != 0.0f && *y != 0.0f;
    }
    return false;
}

void AND_GamepadUpdateAccelerometer(float x, float y, float z)
{
    accelerometerValues[0] = x;
    accelerometerValues[1] = y;
    accelerometerValues[2] = z;
}

void OS_GamepadAccelerometer(float *x, float *y, float *z)
{
    *x = accelerometerValues[0];
    *y = accelerometerValues[1];
    *z = accelerometerValues[2];
}
