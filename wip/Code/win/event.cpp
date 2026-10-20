// Waiting in wip/: AttachInputDevices matches; PadHandler only matches when the unit is compiled with -O3 instead of
// -O2 (with HandlePadUp's test written as `== false`). At -O2 clang keeps HandlePadDown's and HandlePadUp's loops
// (16 and 15 calls), the original unrolls them. Unconfirmed: whether Code/win was built with other flags, or another
// source shape unrolls at -O2. The build has no per-unit flags yet.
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

    for (ButtonNum = JOYBUTTON_ONE; ButtonNum <= JOYBUTTON_SIXTEEN; ButtonNum++)
    {
        JoyButtonPressed = ControlsManager.m_arrJoyButtonState[PadID][ButtonNum - 1] ? (eJOY_BUTTONS)ButtonNum : NO_JOYBUTTONS;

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

    for (ButtonNum = JOYBUTTON_TWO; ButtonNum <= JOYBUTTON_SIXTEEN; ButtonNum++)
    {
        JoyButtonReleased = (ControlsManager.m_arrJoyButtonState[PadID][ButtonNum - 1] == false) ? (eJOY_BUTTONS)ButtonNum : NO_JOYBUTTONS;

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
