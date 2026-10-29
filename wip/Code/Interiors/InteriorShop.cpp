// Work in progress, not built: Code/Interiors/InteriorShop.cpp, 9 of its 10 functions matching.
// Compile with -Isrc/Code/Interiors to check it.
// Left: Shop_FurnishAisles (ours 576 bytes, the original 600; idiff ratio 0.83). The last two AddGotoPt calls take
// `left + i` (i is declared outside its loop, line 492): the original's `mov.w sb, #3` is that value on the path that
// skips the loop, and `m_width - 3` (line 540) its exit value. Everything else lines up but case 0's test: the
// original folds `height <= 0` (a flag hoisted out of the i loop) into `i == width - 1` with `orrs`; ours drops it.
// Why (from -mllvm -print-after-all): SimplifyCFG (before GVN) merges case 0's test with its j loop's rotated guard
// into `or (icmp eq), (xor G, true)`, InstCombine inverts G (one use) into `m_depth <u 8`, the early return's own
// compare, and GVN folds it to false. Compiling our IR (`-S -emit-llvm`) with `%flag = xor i1 G, true` where G is
// the guard cases 1 and 2 share, OR'd into case 0's test, gives 600 bytes (only r4/r5/r6 and the line-490 `top`
// differ): the original's case 0 negates a compare that has other uses, or merges after GVN. Shapes tried without
// a change (576 bytes): the early return as || / two ifs / on right/top / on m_box, an enclosing if (552, worse);
// case 0 as != / < / !(==) / else / break, with braces or not, the loop on height / top - bottom / bottom..top, the
// i test in the loop's condition or body (unswitched, worse), `height > 0` added to the if, `bottom + height` and
// `left + width` for top and right.
#include "Interior.h"
#include "FurnitureManager.h"
#include "../Core/General.h"
#include "../Renderer/2DEffect.h"

void Interior_c::FurnishShop(int32 subType)
{
    m_shopSubType = subType;

    int32 wallSize1 = m_box->m_door;
    int32 wallSize2 = m_box->m_width - m_box->m_door;

    if (wallSize1 <= 6 && wallSize2 <= 5)
    {
        return;
    }

    SetTilesStatus(0, 0, 1, 1, 2, false);
    SetTilesStatus(0, m_box->m_depth - 1, 1, 1, 2, false);
    SetTilesStatus(m_box->m_width - 1, 0, 1, 1, 2, false);
    SetTilesStatus(m_box->m_width - 1, m_box->m_depth - 1, 1, 1, 2, false);

    Shop_PlaceFixedUnits();
    Shop_FurnishEdges();
    Shop_FurnishAisles();
    Shop_FurnishCeiling();
}

bool8 Interior_c::Shop_Place3PieceUnit(int32 type, int32 x, int32 y, int32 dir, int32 len)
{
    int32 w, d;
    Furniture_c *pFurnL;
    Furniture_c *pFurnM;
    Furniture_c *pFurnR;

    if (dir == 2 || dir == 3)
    {
        pFurnL = g_furnitureMan.GetFurniture(m_shopSubType, type + 1, -1, m_box->m_status);
        pFurnR = g_furnitureMan.GetFurniture(m_shopSubType, type, pFurnL->m_refId, m_box->m_status);
    }
    else
    {
        pFurnL = g_furnitureMan.GetFurniture(m_shopSubType, type, -1, m_box->m_status);
        pFurnR = g_furnitureMan.GetFurniture(m_shopSubType, type + 1, pFurnL->m_refId, m_box->m_status);
    }

    pFurnM = g_furnitureMan.GetFurniture(m_shopSubType, type + 2, pFurnL->m_refId, m_box->m_status);

    if (dir == 0 || dir == 2)
    {
        PlaceFurniture(pFurnL, x, y, 0.0f, 1, dir, &w, &d, false);
        x += w;

        for (int32 i = 0; i < len - 2; i++)
        {
            PlaceFurniture(pFurnM, x, y, 0.0f, 1, dir, &w, &d, false);
            x += w;
        }

        PlaceFurniture(pFurnR, x, y, 0.0f, 1, dir, &w, &d, false);
    }
    else
    {
        PlaceFurniture(pFurnL, x, y, 0.0f, 1, dir, &w, &d, false);
        y += d;

        for (int32 i = 0; i < len - 2; i++)
        {
            PlaceFurniture(pFurnM, x, y, 0.0f, 1, dir, &w, &d, false);
            y += d;
        }

        PlaceFurniture(pFurnR, x, y, 0.0f, 1, dir, &w, &d, false);
    }

    return true;
}

int32 Interior_c::Shop_PlaceEdgeUnits(int32 type, int32 x, int32 y, int32 dir)
{
    int32 unitId;

    int32 dir2;
    dir2 = 2;

    if (dir == 0 || dir == 2)
    {
        dir2 = 1;
    }

    int32 space = GetNumEmptyTiles(x, y, dir2, 1);

    if (space < 2)
        return 1;

    int32 len = CGeneral::GetRandomNumberInRange(2, 5);

    if (space == 3)
    {
        len = 3;
    }
    else if (space - len < 0)
    {
        len = space;
    }
    else if (space - len == 1)
    {
        len--;
    }

    if (type == -1)
    {
        unitId = 9;
        Shop_Place3PieceUnit(unitId, x, y, dir, len);
    }
    else
    {
        Shop_Place3PieceUnit(type, x, y, dir, len);
    }

    return len;
}

int32 Interior_c::Shop_PlaceCounter(bool8 onLeft)
{
    int32 w, d;
    Furniture_c *pCheckout = g_furnitureMan.GetFurniture(0, 12, -1, m_box->m_status);
    Furniture_c *pBasket = g_furnitureMan.GetFurniture(0, 13, -1, m_box->m_status);
    int32 dir = CGeneral::GetRandomNumberInRange(0, 4);

    if (onLeft)
    {
        int32 currX = m_box->m_door - 5;
        PlaceFurniture(pCheckout, currX, 1, 0.0f, 1, 0, &w, &d, false);
        SetTilesStatus(currX - 1, 0, w + 1, 1, 2, false);
        PlaceFurniture(pBasket, m_box->m_door + 1, 0, 0.0f, 1, dir, &w, &d, true);
        return currX + 2;
    }
    else
    {
        int32 currX = m_box->m_door + 2;
        PlaceFurniture(pCheckout, currX, 1, 0.0f, 1, 0, &w, &d, false);
        SetTilesStatus(currX, 0, w + 1, 1, 2, false);
        PlaceFurniture(pBasket, m_box->m_door - 2, 0, 0.0f, 1, dir, &w, &d, true);
        return currX + 2;
    }
}

void Interior_c::Shop_PlaceFixedUnits()
{
    if (m_box->m_door == -1)
        return;

    SetTilesStatus(m_box->m_door - 1, 0, 2, 1, 7, false);

    int32 shopKeeperX;
    int32 spaceL = m_box->m_door;
    int32 spaceR = m_box->m_width - m_box->m_door;

    if (spaceL >= 8 && spaceR >= 8)
    {
        shopKeeperX = Shop_PlaceCounter(CGeneral::GetRandomTrueFalse());
    }
    else if (spaceR >= 8)
    {
        shopKeeperX = Shop_PlaceCounter(false);
    }
    else if (spaceL >= 8)
    {
        shopKeeperX = Shop_PlaceCounter(true);
    }
    else
    {
        shopKeeperX = 0;
    }

    AddInteriorInfo(9, shopKeeperX, 2.0f, 0, NULL);
    AddInteriorInfo(10, shopKeeperX, 0.0f, 2, NULL);
}

int32 Interior_c::Shop_GetRandomUnitType()
{
    int32 unitId = CGeneral::GetRandomNumberInRange(0, 100);

    if (unitId > 50)
    {
        unitId = 0;
    }
    else if (unitId > 25)
    {
        unitId = 3;
    }
    else if (unitId > 10)
    {
        unitId = 6;
    }
    else
    {
        unitId = 9;
    }

    return unitId;
}

void Interior_c::Shop_FurnishEdges()
{
    int32 left = 0;
    int32 right = m_box->m_width - 1;

    int32 bottom = 0;
    int32 top = m_box->m_depth - 1;

    int32 currX, currY, unitType;

    unitType = Shop_GetRandomUnitType();
    for (currX = 1; currX < right;)
    {
        currX += Shop_PlaceEdgeUnits(unitType, currX, top, 0);
    }

    unitType = Shop_GetRandomUnitType();
    top--;
    for (currY = 1; currY <= top;)
    {
        currY += Shop_PlaceEdgeUnits(unitType, left, currY, 1);
    }

    unitType = Shop_GetRandomUnitType();
    for (currY = 1; currY <= top;)
    {
        currY += Shop_PlaceEdgeUnits(unitType, right, currY, 3);
    }

    right--;

    for (int32 j = 1; j <= right; j++)
    {
        if (m_box->m_tDoorStart == -1 || j < m_box->m_tDoorStart || j > m_box->m_tDoorEnd)
        {
            Shop_AddShelfInfo(j, top, 2);
        }

        if (GetTileStatus(j, 1) == 0)
        {
            SetTilesStatus(j, 1, 1, 1, 2, false);
        }
    }

    top--;

    for (int32 j = 2; j <= top; j++)
    {
        if (m_box->m_lDoorStart == -1 || j < m_box->m_lDoorStart || j > m_box->m_lDoorEnd)
        {
            Shop_AddShelfInfo(1, j, 3);
        }

        if (m_box->m_rDoorStart == -1 || j < m_box->m_rDoorStart || j > m_box->m_rDoorEnd)
        {
            Shop_AddShelfInfo(right, j, 1);
        }
    }

    right--;

    for (int32 j = 2; j <= right; j++)
    {
        if (GetTileStatus(j, 2) == 0)
        {
            SetTilesStatus(j, 2, 1, 1, 2, false);
        }

        SetTilesStatus(j, top, 1, 1, 3, false);
    }

    for (int32 j = 3; j < top; j++)
    {
        SetTilesStatus(2, j, 1, 1, 3, false);
        SetTilesStatus(right, j, 1, 1, 3, false);
    }

    SetTilesStatus(3, 3, right - 3, 1, 3, false);
}

void Interior_c::Shop_FurnishAisles()
{
    int32 left = 3;
    int32 right = m_box->m_width - 3;

    int32 bottom = 4;
    int32 top = m_box->m_depth - 3;

    int32 width = right - left;
    int32 height = top - bottom;

    if (width <= 0 || height <= 0)
    {
        return;
    }

    int32 aisleSize = 4;

    AddGotoPt(left - 1, bottom - 1, -0.5f, -0.5f);
    AddGotoPt(left - 1, top, -0.5f, 0.5f);

    int32 i;
    for (i = 0; i < width; i++)
    {
        int32 currY = bottom;

        int32 unitType = Shop_GetRandomUnitType();

        switch (i % aisleSize)
        {
        case 0:
            if (i != width - 1)
            {
                for (int32 j = 0; j < height; j++)
                {
                    currY += Shop_PlaceEdgeUnits(unitType, left + i, currY, 3);
                }
            }
            break;

        case 1:
            for (int32 j = 0; j < height; j++)
            {
                currY += Shop_PlaceEdgeUnits(unitType, left + i, currY, 1);
            }
            break;

        case 2:
            for (int32 j = 0; j < height; j++)
            {
                Shop_AddShelfInfo(left + i, bottom + j, 3);
            }
            break;

        case 3:
            SetTilesStatus(left + i, bottom, 1, height, 3, false);
            AddGotoPt(left + i, bottom - 1, -0.5f, -0.5f);
            AddGotoPt(left + i, top, -0.5f, 0.5f);
            break;
        }
    }

    AddGotoPt(left + i, bottom - 1, 0.5f, -0.5f);
    AddGotoPt(left + i, top, 0.5f, 0.5f);
}

void Interior_c::Shop_FurnishCeiling()
{
    // the original's body left no code, only these locals in the DWARF
    Furniture_c *pFurn;

    int32 left;
    int32 right;

    int32 bottom;
    int32 top;
}

void Interior_c::Shop_AddShelfInfo(int32 tileX, int32 tileY, int32 dir)
{
    static int32 lastPlacement = 2;

    if (lastPlacement > 1)
    {
        if (CGeneral::GetRandomNumberInRange(0, 100) > 60)
        {
            AddInteriorInfo(8, tileX, tileY, dir, NULL);
            lastPlacement = 0;
        }
    }

    lastPlacement++;
}
