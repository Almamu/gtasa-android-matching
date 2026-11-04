#include "../Core/dma.h"
#include "../Core/Pad.h"
#include "../Core/controllerconfig.h"
#include "../skeleton/skeleton.h"

RwInt32 LastFiveKeyPresses[5];

static RsEventStatus HandlePadDown(RwInt32 *pPadID)
{
    bool UsingDebugPad = false;
    RwInt32 PadID;
    eJOY_BUTTONS JoyButtonPressed;
    RwInt32 ButtonNum;

    PadID = *pPadID;

    CPad::GetPad(PadID);

    if (CPad::GetMapPadOneToPadTwo())
    {
        PadID = 1;
    }

    ControlsManager.UpdateJoyButtonState(PadID);

    for (ButtonNum = 0; ButtonNum < 16; ButtonNum++)
    {
        if (ControlsManager.m_arrJoyButtonState[PadID][ButtonNum])
            JoyButtonPressed = (eJOY_BUTTONS)(ButtonNum + 1);
        else
            JoyButtonPressed = NO_JOYBUTTONS;

        ControlsManager.UpdateJoyInConfigMenus_ButtonDown(JoyButtonPressed, PadID);
    }

    return rsEVENTPROCESSED;
}

static RsEventStatus HandlePadUp(RwInt32 *pPadID)
{
    bool InCutScene = false;
    bool UsingDebugPad = false;
    RwInt32 PadID;
    eJOY_BUTTONS JoyButtonReleased;
    RwInt32 ButtonNum;

    PadID = *pPadID;

    CPad::GetPad(PadID);

    if (CPad::GetMapPadOneToPadTwo())
    {
        PadID = 1;
    }

    ControlsManager.UpdateJoyButtonState(PadID);

    for (ButtonNum = 1; ButtonNum < 16; ButtonNum++)
    {
        JoyButtonReleased = (ControlsManager.m_arrJoyButtonState[PadID][ButtonNum] == false)
                                ? (eJOY_BUTTONS)(ButtonNum + 1)
                                : NO_JOYBUTTONS;

        ControlsManager.UpdateJoyInConfigMenus_ButtonUp(JoyButtonReleased, PadID);
    }

    return rsEVENTPROCESSED;
}

static RsEventStatus PadHandler(RsEvent event, void *param)
{
    switch (event)
    {
    case rsPADBUTTONDOWN:
    {
        return HandlePadDown((RwInt32 *)param);
    }

    case rsPADBUTTONUP:
    {
        return HandlePadUp((RwInt32 *)param);
    }

    default:
    {
        return rsEVENTNOTPROCESSED;
    }
    }
}

RwBool AttachInputDevices()
{
    RsInputDeviceAttach(rsPAD, PadHandler);

    return TRUE;
}
