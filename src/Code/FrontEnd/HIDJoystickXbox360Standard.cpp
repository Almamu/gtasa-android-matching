#include "HIDJoystickXbox360Standard.h"
#include "../Maths/Rect.h"
#include <string.h>

CHIDJoystickXbox360Standard::CHIDJoystickXbox360Standard(const char *pszTextureName)
    : CHIDJoystick(pszTextureName)
{
    AddMapping(0, HID_MAPPING_SPRINT);
    AddMapping(69, HID_MAPPING_ACCELERATE);
    AddMapping(1, HID_MAPPING_ATTACK);
    AddMapping(2, HID_MAPPING_JUMP);
    AddMapping(68, HID_MAPPING_BRAKE);
    AddMapping(3, HID_MAPPING_ENTER_CAR);
    AddMapping(5, HID_MAPPING_CAMERA_CLOSER);
    AddMapping(5, HID_MAPPING_CAMERA_FARTHER);
    AddMapping(8, HID_MAPPING_RADIO_PREV_STATION);
    AddMapping(9, HID_MAPPING_RADIO_NEXT_STATION);
    AddMapping(10, HID_MAPPING_VITAL_STATS);
    AddMapping(6, HID_MAPPING_PREV_WEAPON);
    AddMapping(2, HID_MAPPING_HANDBRAKE);
    AddMapping(7, HID_MAPPING_NEXT_WEAPON);
    AddMapping(12, HID_MAPPING_CROUCH);
    AddMapping(12, HID_MAPPING_HORN);
    AddMapping(13, HID_MAPPING_PED_LOOK_BACK);
    AddMapping(4, HID_MAPPING_RADAR);
    AddMapping(6, HID_MAPPING_VEHICLE_LOOK_LEFT);
    AddMapping(7, HID_MAPPING_VEHICLE_LOOK_RIGHT);
    AddMapping(3, HID_MAPPING_MISSION_START_AND_CANCEL);
    AddMapping(13, HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE);
    AddMapping(1, HID_MAPPING_AUTO_HYDRAULICS);
    AddMapping(68, HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE);
    AddMapping(6, HID_MAPPING_WEAPON_ZOOM_IN);
    AddMapping(7, HID_MAPPING_WEAPON_ZOOM_OUT);
    AddMapping(69, HID_MAPPING_ENTER_AND_EXIT_TARGETING);
    AddMapping(10, HID_MAPPING_VEHICLE_BOMB);
    AddMapping(6, HID_MAPPING_TURRET_LEFT);
    AddMapping(7, HID_MAPPING_TURRET_RIGHT);
    AddMapping(64, HID_MAPPING_VEHICLE_STEER_X);
    AddMapping(65, HID_MAPPING_VEHICLE_STEER_Y);
    AddMapping(66, HID_MAPPING_LOOK_X);
    AddMapping(67, HID_MAPPING_LOOK_Y);
    AddMapping(64, HID_MAPPING_PED_MOVE_X);
    AddMapping(65, HID_MAPPING_PED_MOVE_Y);
    AddMapping(1, HID_MAPPING_MAGNET);
    AddMapping(4, HID_MAPPING_SKIP_CUTSCENE);
    AddMapping(0, HID_MAPPING_SKIP_CUTSCENE);
    AddMapping(10, HID_MAPPING_GANG_RECRUIT);
    AddMapping(11, HID_MAPPING_GANG_IGNORE);
    AddMapping(8, HID_MAPPING_GANG_FOLLOW);
    AddMapping(9, HID_MAPPING_GANG_HOLD_POSITION);
    AddMapping(65, HID_MAPPING_RHYTHM_UP);
    AddMapping(65, HID_MAPPING_RHYTHM_DOWN);
    AddMapping(64, HID_MAPPING_RHYTHM_LEFT);
    AddMapping(64, HID_MAPPING_RHYTHM_RIGHT);
    AddMapping(1, HID_MAPPING_DROP_CRANE);
    AddMapping(3, HID_MAPPING_DROP_ITEM);
    AddMapping(68, HID_MAPPING_PHONE);
    AddMapping(1, HID_MAPPING_NITRO);
    AddMapping(2, HID_MAPPING_CRANE_UP);
    AddMapping(0, HID_MAPPING_CRANE_DOWN);
    AddMapping(0, HID_MAPPING_ACCEPT);
    AddMapping(3, HID_MAPPING_CANCEL);
    AddMapping(0, HID_MAPPING_GRAB);
    AddMapping(1, HID_MAPPING_STINGER);
    AddMapping(9, HID_MAPPING_MENU_DOWN);
    AddMapping(8, HID_MAPPING_MENU_UP);
    AddMapping(10, HID_MAPPING_MENU_LEFT);
    AddMapping(11, HID_MAPPING_MENU_RIGHT);
    AddMapping(4, HID_MAPPING_MENU_ACCEPT);
    AddMapping(0, HID_MAPPING_MENU_ACCEPT);
    AddMapping(1, HID_MAPPING_MENU_BACK);
    AddMapping(5, HID_MAPPING_MENU_MAP);
    AddMapping(0, HID_MAPPING_ARCADE_BUTTON);
    AddMapping(5, HID_MAPPING_ARCADE_RESET);
    AddMapping(3, HID_MAPPING_ARCADE_POWER_OFF);
    AddMapping(64, HID_MAPPING_ARCADE_JOYSTICK);
    AddMapping(2, HID_MAPPING_GYM_ACTION);
    AddMapping(10, HID_MAPPING_GYM_EASIER_LEVEL);
    AddMapping(11, HID_MAPPING_GYM_HARDER_LEVEL);
    AddMapping(7, HID_MAPPING_BLACK_JACK_SPLIT);
    AddMapping(2, HID_MAPPING_BLACK_JACK_DOUBLE);
    AddMapping(0, HID_MAPPING_BLACK_JACK_HIT);
    AddMapping(1, HID_MAPPING_BLACK_JACK_STAND);
    AddMapping(1, HID_MAPPING_PLACE_BET);
    AddMapping(2, HID_MAPPING_REMOVE_BET);
    AddMapping(6, HID_MAPPING_PREV_TARGET);
    AddMapping(7, HID_MAPPING_NEXT_TARGET);
    AddMapping(0, HID_MAPPING_WAYPOINT_BLIP);
    AddMapping(10, HID_MAPPING_HELICOPTER_MAGNET_UP);
    AddMapping(11, HID_MAPPING_HELICOPTER_MAGNET_DOWN);
    AddMapping(13, HID_MAPPING_LOCK_HYDRAULICS);
    AddMapping(1, HID_MAPPING_FLIGHT_PRIMARY_ATTACK);
    AddMapping(0, HID_MAPPING_FLIGHT_SECONDARY_ATTACK);
    AddMapping(0, HID_MAPPING_BASKETBALL_SHOOT);
    AddMapping(0, HID_MAPPING_BUNNY_HOP);
    AddMapping(6, HID_MAPPING_MAP_ZOOM_IN);
    AddMapping(7, HID_MAPPING_MAP_ZOOM_OUT);
    AddMapping(0, HID_MAPPING_ALT_ATTACK);
    AddMapping(2, HID_MAPPING_BLOCK);
    AddMapping(6, HID_MAPPING_TAKE_COVER_LEFT);
    AddMapping(7, HID_MAPPING_TAKE_COVER_RIGHT);
    AddMapping(12, HID_MAPPING_TOGGLE_LANDING_GEAR);
    AddMapping(6, HID_MAPPING_KISS);
    AddMapping(3, HID_MAPPING_DANCING_UP);
    AddMapping(0, HID_MAPPING_DANCING_DOWN);
    AddMapping(2, HID_MAPPING_DANCING_LEFT);
    AddMapping(1, HID_MAPPING_DANCING_RIGHT);
}

CRect CHIDJoystickXbox360Standard::FindUVsFromMapping(const char *pszCharacters, HIDMapping Mapping, bool bNegated)
{
    float fUVScale = 0.125f;
    int nCellX = 0;
    int nCellY = 0;

    for (int i = 0; i < m_Mappings.n(); i++)
    {
        if (m_Mappings[i].mapping == Mapping)
        {
            switch (m_Mappings[i].nButtonID)
            {
            case 0:
            case 1:
            case 2:
            case 3:
                nCellX = m_Mappings[i].nButtonID;
                nCellY = 1;
                break;
            case 4:
                nCellX = 1;
                nCellY = 0;
                break;
            case 5:
                nCellX = 0;
                nCellY = 0;
                break;
            case 6:
                nCellX = 2;
                nCellY = 2;
                break;
            case 7:
                nCellX = 3;
                nCellY = 2;
                break;
            case 8:
                nCellX = 4;
                nCellY = 3;
                break;
            case 9:
                nCellX = 1;
                nCellY = 3;
                break;
            case 10:
                nCellX = 2;
                nCellY = 3;
                break;
            case 11:
                nCellX = 3;
                nCellY = 3;
                break;
            case 12:
                nCellX = 0;
                nCellY = 5;
                break;
            case 13:
                nCellX = 0;
                nCellY = 6;
                break;
            case 64:
            case 65:
                nCellX = 0;
                nCellY = 3;
                break;
            case 66:
            case 67:
                nCellX = 0;
                nCellY = 4;
                break;
            case 68:
                nCellX = 0;
                nCellY = 2;
                break;
            case 69:
                nCellX = 1;
                nCellY = 2;
                break;
            }
        }
    }

    if (pszCharacters)
    {
        if (strstr(pszCharacters, "widget_ped_move_left"))
        {
            nCellX = 2;
            nCellY = 5;
        }
        else if (strstr(pszCharacters, "widget_ped_move_right"))
        {
            nCellX = 3;
            nCellY = 5;
        }
        else if (strstr(pszCharacters, "widget_vehicle_steer_left"))
        {
            nCellX = 2;
            nCellY = 5;
        }
        else if (strstr(pszCharacters, "widget_vehicle_steer_right"))
        {
            nCellX = 3;
            nCellY = 5;
        }
        else if (strstr(pszCharacters, "widget_ped_move_up"))
        {
            nCellX = 4;
            nCellY = 5;
        }
        else if (strstr(pszCharacters, "widget_ped_move_down"))
        {
            nCellX = 1;
            nCellY = 5;
        }
    }

    return CRect(nCellX * fUVScale, nCellY * fUVScale, (nCellX + 1) * fUVScale, (nCellY + 1) * fUVScale);
}
