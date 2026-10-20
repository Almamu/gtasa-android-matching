#pragma once

typedef enum
{
    OSGT_Xbox360,
    OSGT_XperiaPlay,
    OSGT_60beat,
    OSGT_Gamestop,
    OSGT_Moga,
    OSGT_Generic,
    OSGT_Nyko,
    OSGT_MogaPro,
    OSGT_PS3,
    OSGT_IOSExtended,
    OSGT_IOSSimple,
    OSGT_IOSMicro,
    OSGT_AmazonRemote,
    OSGT_AmazonGamepad,
    OSGT_AndroidTV,
} OSGamepadType;

typedef struct
{
    int padId;
    OSGamepadType padType;
    int buttonId;
} OS_GamepadButtonEventInfo;

typedef struct
{
    int padId;
    OSGamepadType padType;
    int isConnected;
} OS_GamepadConnectionEventInfo;
