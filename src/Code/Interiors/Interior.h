// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Control/pathfind.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Effects/fxList.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"
#include "../../RWMBR/SDK/src/plcore/batypes.h"

class CEntity;
struct CInteriorAttr;
class CVector;
class FurnitureEntity_c;
class Furniture_c;
class InteriorGroup_c;

// The statuses of Interior_c::m_tiles (SetTilesStatus, GetTileStatus). Not in the DWARF: names ours, from their uses
// (unconfirmed). Nothing sets 1.
enum
{
    TILE_EMPTY = 0,
    TILE_RESERVED = 2,  // kept free of furniture: corners, beside beds, rugs and the items left on the floor
    TILE_ROUTE,  // the walkway the furnishing leaves, where the goto points go
    TILE_GOTO_PT,  // a goto point's tile (AddGotoPt)
    TILE_FURNITURE,  // under a piece of furniture
    TILE_TALL_FURNITURE,  // under a tall one (Furniture_c::m_isTall)
    TILE_DOORWAY,  // in front of the door
    TILE_DOOR,  // a door in a side wall (CInteriorAttr's door ranges)
    TILE_WINDOW,  // a window (CInteriorAttr's window ranges): furniture that fits may stand there
    TILE_FURNITURE_ON_WINDOW,  // furniture placed on a window tile
    TILE_NOGO,  // CInteriorAttr's no-go areas
};

// InteriorInfo_t::type: what a ped does at the spot (CTaskInteriorUseInfo::CreateNextSubTask). Not in the DWARF:
// names ours, from their uses (unconfirmed).
enum
{
    INTINFO_TV,  // the corner a lounge's TV stands in (Lounge_AddTV); no task looks for it
    INTINFO_CHAIR,  // a chair or sofa: sit
    INTINFO_WALL,  // a free tile along a lounge's walls: stand
    INTINFO_BED_LEFT,  // lie in bed
    INTINFO_BED_RIGHT,  // lie in bed, on its right-hand side
    INTINFO_SINK,  // a kitchen's sink
    INTINFO_DESK,  // an office desk's chair: sit at the desk
    INTINFO_OFFICE_UNIT,  // a water cooler or filing cabinet: stand
    INTINFO_SHOP_SHELF,  // look at or take from a shelf
    INTINFO_SHOP_COUNTER,  // the customers' side of the counter: pay
    INTINFO_SHOPKEEPER,  // behind the counter
};

typedef struct
{
    int8 tileX;
    int8 tileY;
    int8 link1;
    int8 link2;
    RwV3d pos;
} GotoPt_t;

struct InteriorInfo_t
{
    int8 type;
    bool8 beingUsed;
    RwV3d pos;
    RwV3d dir;
    CEntity *pNoCollisionEntity;
};

// Names ours, not the original's (unconfirmed): local tile axes, from AddInteriorInfo/GetNumEmptyTiles.
enum
{
    INTERIOR_DIR_NEG_Y = 0,
    INTERIOR_DIR_POS_X = 1,
    INTERIOR_DIR_POS_Y = 2,
    INTERIOR_DIR_NEG_X = 3,
};

class Interior_c : public ListItem_c
{
    // not in the DWARF (friends never are): the group reads the private tile helpers
    friend class InteriorGroup_c;

public:
    int32 m_id;
    InteriorGroup_c *m_pInteriorGroup;
    int32 m_areaCode;
    CInteriorAttr *m_box;
    RwMatrix m_mat;
    float m_distSq;
    List_c m_furnitureEntityList;
    uint8 m_tiles[30][30];
    CNodeAddress m_exitAddr;
    CNodeAddress m_doorAddr;
    RwV3d m_exitPos;
    RwV3d m_doorPos;
    int8 m_numGotoPts;
    int8 m_numInteriorInfos;
    GotoPt_t m_gotoPts[16];
    GotoPt_t m_exitPts[8];
    InteriorInfo_t m_interiorInfos[16];
    int8 m_shopSubType;
    int8 m_style;
    int8 m_style2;
    Interior_c();
    ~Interior_c();
    int32 Init(RwV3d *pos);
    void Exit();
    FurnitureEntity_c *GetFurnitureEntity(CEntity *pEntity);
    bool8 GetBoundingBox(FurnitureEntity_c *pFurnitureEntity, CVector *pCorner);
    void FindBoundingBox(int32 x, int32 y, int32 *minX, int32 *maxX, int32 *minY, int32 *maxY, int32 *tileInfo);
    bool8 IsPtInside(RwV3d *pos, float widthBias, float depthBias, float heightBias);
private:
    void CalcMatrix(RwV3d *pos);
    void CalcExitPts();
    bool8 IsVisible();
    void Furnish();
    void Unfurnish();
    CEntity *PlaceFurniture(Furniture_c *pFurn, int32 x, int32 y, float z, int32 heightInfo, int32 dir, int32 *w,
                            int32 *d, bool8 force);
    CEntity *PlaceFurnitureOnWall(int32 interior, int32 subGroup, int32 type, float z, int32 heightInfo, int32 wallId,
                                  int32 pos, int32 offset, int32 *retWallId, int32 *retPos, int32 *x, int32 *y,
                                  int32 *w, int32 *d);
    CEntity *PlaceFurnitureInCorner(int32 interior, int32 subGroup, int32 type, float z, int32 heightInfo, int32 wallId,
                                    int32 offset, int32 *retWallId, int32 *x, int32 *y, int32 *w, int32 *d);
    CEntity *PlaceObject(bool8 isStealable, Furniture_c *pFurn, float x, float y, float z, float rot);
    void ResetTiles();
    bool8 CheckTilesEmpty(int32 x, int32 y, int32 w, int32 d, bool8 canPlaceOnWindow);
    void SetTilesStatus(int32 x, int32 y, int32 w, int32 d, int32 status, bool8 force);
    void SetCornerTiles(int32 wallId, int32 size, int32 status, bool8 force);
    int32 GetTileStatus(int32 x, int32 y);
    int32 GetNumEmptyTiles(int32 x, int32 y, int32 dir, int32 size);
    int32 FindFirstEmptyTile(int32 x, int32 y, int32 dir);
    void GetRandomTile(int32 status, int32 *x, int32 *y);
    void GetTileCentre(float x, float y, RwV3d *centre);
    bool8 FindEmptyTiles(int32 w, int32 h, int32 *x, int32 *y);
    void AddGotoPt(int32 tileX, int32 tileY, float offsetX, float offsetY);
    bool8 AddInteriorInfo(int32 type, float tileX, float tileY, int32 dir, CEntity *pNoCollisionEntity);
    void AddPickups();
    void FurnishShop(int32 subType);
    int32 Shop_PlaceCounter(bool8 onLeft);
    void Shop_PlaceFixedUnits();
    void Shop_FurnishEdges();
    int32 Shop_GetRandomUnitType();
    int32 Shop_PlaceEdgeUnits(int32 type, int32 x, int32 y, int32 dir);
    bool8 Shop_Place3PieceUnit(int32 type, int32 x, int32 y, int32 dir, int32 len);
    void Shop_FurnishAisles();
    void Shop_FurnishCeiling();
    void Shop_AddShelfInfo(int32 tileX, int32 tileY, int32 dir);
    void FurnishOffice();
    void Office_FurnishEdges();
    void Office_FurnishCenter();
    int32 Office_PlaceEdgeDesks(int32 type, int32 x, int32 y, int32 dir, int32 wall);
    int32 Office_PlaceEdgeFillers(int32 type, int32 x, int32 y, int32 dir, int32 wall);
    int32 Office_PlaceDeskQuad(int32 formation, int32 tileX, int32 tileY, int32 type);
    int32 Office_PlaceDesk(int32 tileX, int32 tileY, int32 dir, int32 pedChance, bool8 lShape, int32 type);
    void FurnishLounge();
    void Lounge_AddTV(int32 wallId, int32 x, int32 y, int32 d);
    void Lounge_AddHifi(int32 wallId, int32 x, int32 y, int32 d);
    void Lounge_AddChairInfo(int32 wallId, int32 pos, CEntity *pChairEntity);
    void Lounge_AddSofaInfo(int32 wallId, int32 pos, CEntity *pSofaEntity);
    void FurnishKitchen();
    void Kitchen_FurnishEdges();
    void FurnishBedroom();
    void Bedroom_AddTableItem(int32 interior, int32 subGroup, int32 wallId, int32 x, int32 y, int32 d);
};
