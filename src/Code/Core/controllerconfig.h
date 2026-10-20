// Partial: declarations are added as decompiled units need them.
#pragma once

#include "dma.h"
#include "../../RWMBR/SDK/os/mbr/ostypes.h"

class CMouseControllerState;

enum eMouseButtons
{
    NO_BUTTON,
    LEFT_MS_BUTTON,
    MIDDLE_MS_BUTTON,
    RIGHT_MS_BUTTON,
    WHEEL_MS_UP,
    WHEEL_MS_DOWN,
    FIRST_MS_X_BUTTON,
    SECOND_MS_X_BUTTON,
};

enum eJOY_BUTTONS
{
    NO_JOYBUTTONS,
    JOYBUTTON_ONE,
    JOYBUTTON_TWO,
    JOYBUTTON_THREE,
    JOYBUTTON_FOUR,
    JOYBUTTON_FIVE,
    JOYBUTTON_SIX,
    JOYBUTTON_SEVEN,
    JOYBUTTON_EIGHT,
    JOYBUTTON_NINE,
    JOYBUTTON_TEN,
    JOYBUTTON_ELEVEN,
    JOYBUTTON_TWELVE,
    JOYBUTTON_THIRTEEN,
    JOYBUTTON_FOURTEEN,
    JOYBUTTON_FIFTHTEEN,
    JOYBUTTON_SIXTEEN,
};

enum eContSetOrder
{
    NO_ORDER_SET,
    FIRST,
    SECOND,
    THIRD,
    FOURTH,
};

class CControllerConfig
{
public:
    UInt32 m_uiActionInitiator;
    eContSetOrder m_uiSetOrder;
    CControllerConfig();
};

class CControllerConfigManager
{
public:
    bool m_bJoyJustInitialised;
    int m_OldJoyState;
    int m_NewJoyState;
    GxtChar m_arrControllerActionName[182][40];
    bool m_arrJoyButtonState[2][17];
    CControllerConfig ConfigurationForAction[182][4];
    bool m_bStickL_X_Rgh_Lft_MovementBothDown[4];
    bool m_bStickL_Up_Dwn_MovementBothDown[4];
    bool m_bStickR_X_Rgh_Lft_MovementBothDown[4];
    bool m_bStickR_Up_Dwn_MovementBothDown[4];
    bool MouseFoundInitSet;
    CControllerConfigManager();
    void UpdateJoyInConfigMenus_ButtonDown(RwInt32 ButtonPress, int PadNumber);
    void UpdateJoyInConfigMenus_ButtonUp(RwInt32 ButtonPress, int PadNumber);
    void UpdateJoyButtonState(int PadID);
    eJOY_BUTTONS GetJoyButtonJustDown();
    void InitDefaultControlConfiguration();
    void InitDefaultControlConfigMouse(const CMouseControllerState &MouseSetUp, bool bMouseControls);
    void InitDefaultControlConfigJoyPad(UInt32 NumButtons);
    void MakeControllerActionsBlank();
};

// defined in ControllerConfig.cpp
extern "C" CControllerConfigManager ControlsManager;
