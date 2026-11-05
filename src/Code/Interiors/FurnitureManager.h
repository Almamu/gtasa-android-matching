// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Effects/fxList.h"
#include "../Renderer/2DEffect.h"

class CEntity;
class Furniture_c;

// The furniture subgroups of each furniture group (an eInteriorType: IT_SHOP's, IT_OFFICE's...), as
// FurnitureManager_c::GetSubGroupId reads them from furnitur.dat. Not in the DWARF: names ours, the data file's
// strings (unconfirmed). A shop unit's three pieces follow each other: left, right, middle.
enum
{
    SHOP_UNIT1_L,
    SHOP_UNIT1_R,
    SHOP_UNIT1_M,
    SHOP_UNIT2_L,
    SHOP_UNIT2_R,
    SHOP_UNIT2_M,
    SHOP_UNIT3_L,
    SHOP_UNIT3_R,
    SHOP_UNIT3_M,
    SHOP_UNIT4_L,
    SHOP_UNIT4_R,
    SHOP_UNIT4_M,
    SHOP_CHECKOUTS,
    SHOP_BASKETS,
    SHOP_LIGHTS,
};

enum
{
    OFFICE_DESKS,
    OFFICE_CHAIRS,
    OFFICE_WATERCOOLERS,
    OFFICE_FILINGCABS,
};

enum
{
    LOUNGE_SOFAS,
    LOUNGE_CHAIRS,
    LOUNGE_TVSTANDS,
    LOUNGE_TVS,
    LOUNGE_TABLES,
    LOUNGE_LAMPS,
    LOUNGE_HIFI_TABLES,
    LOUNGE_VIDEOS,
    LOUNGE_HIFIS,
    LOUNGE_CONSOLES,
};

enum
{
    BEDROOM_BEDS,
    BEDROOM_TABLES,
    BEDROOM_DRAWERS,
    BEDROOM_WARDROBES,
};

enum
{
    KITCHEN_UNIT_L,
    KITCHEN_UNIT_M,
    KITCHEN_UNIT_R,
    KITCHEN_UNIT_SINKS,
    KITCHEN_UNIT_FRIDGES,
    KITCHEN_UNIT_OVENS,
    KITCHEN_UNIT_WASHERS,
    KITCHEN_UNIT_CORNERS,
    KITCHEN_MICROWAVES,
    KITCHEN_TOASTERS,
    KITCHEN_TVS,
};

enum
{
    MISC_PLANTS,
    MISC_LIGHTS,
    MISC_RUGS,
    MISC_PLATES,
    MISC_FOOD,
    MISC_MAGAZINES,
    MISC_CLOTHES,
};

class FurnitureEntity_c : public ListItem_c
{
public:
    CEntity *m_pData;
    uint16 m_tileX;
    uint16 m_tileY;
};

class Furniture_c : public ListItem_c
{
public:
    uint16 m_modelIndex;
    int16 m_refId;
    uint8 m_width;
    uint8 m_depth;
    uint8 m_ratingMin;
    uint8 m_ratingMax;
    bool8 m_onWindowTile;
    bool8 m_isTall;
    bool8 m_isStealable;
    uint8 m_maxAngle;
};

class FurnitureSubGroup_c : public ListItem_c
{
public:
    int32 m_id;
    List_c m_furnitureList;
    bool8 m_onWindowTile;
    bool8 m_isTall;
    bool8 m_isStealable;
    bool8 AddFurniture(uint16 modelIndex, int16 refId, uint8 minRating, uint8 maxRating, uint8 maxAngle);
    Furniture_c *GetFurniture(int16 refId, uint8 rating);
    int32 GetRandomId(uint8 rating);
};

class FurnitureGroup_c
{
public:
    List_c m_subGroupList;
    int32 Init();
    void Exit();
    bool8 AddSubGroup(int32 subGroupId, int32 minW, int32 minD, int32 maxW, int32 maxD, bool8 onWindow, bool8 isTall,
                      bool8 isStealable);
    bool8 AddFurniture(int32 subGroupId, uint16 modelIndex, int16 refId, uint8 minRating, uint8 maxRating,
                       uint8 maxAngle);
    Furniture_c *GetFurniture(int32 subGroupId, int16 refId, uint8 rating);
    int32 GetRandomId(int32 subGroupId, uint8 rating);
};

class FurnitureManager_c
{
public:
    FurnitureGroup_c m_groups[MAX_NUM_INTERIOR_TYPES];
    FurnitureEntity_c m_furnitureEntities[512];
    List_c m_furnitureEntityPool;
    int32 Init();
    void Exit();
    Furniture_c *GetFurniture(int32 groupId, int32 subGroupId, int16 refId, uint8 rating);
    int32 GetRandomId(int32 groupId, int32 subGroupId, uint8 rating);
    void LoadFurniture();
    int32 GetGroupId(char *groupString);
    int32 GetSubGroupId(char *subGroupString);
};

// defined in FurnitureManager.cpp
extern FurnitureManager_c g_furnitureMan;
extern uint16 g_currSubGroupId;
extern FurnitureSubGroup_c g_subGroupStore[128];
extern uint16 g_currFurnitureId;
extern Furniture_c g_furnitureStore[256];
