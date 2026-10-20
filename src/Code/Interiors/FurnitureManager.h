// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Effects/fxList.h"

class CEntity;
class Furniture_c;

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
    FurnitureGroup_c m_groups[9];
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
