// Not matching yet (1 of 2 functions match with `tools/funcdiff.py`; build it from `src/Code/Interiors/` to check):
// - Interior_c::Kitchen_FurnishEdges: 1984 bytes against 2028. Every call matches in order and arguments; the
//   original spills numUnitInfos, top, width, depth and right (frame 0x258, ours 0x250) and its door/window clamp
//   block is a longer select chain with uxtb (clamp and min-selection shapes tried).
#include "Interior.h"
#include "FurnitureManager.h"
#include "../Core/General.h"
#include "../Maths/Maths.h"
#include "../Renderer/2DEffect.h"

void Interior_c::FurnishKitchen()
{
    SetTilesStatus(m_box->m_door - 1, 0, 2, 1, 7, false);

    int32 bottom = 1;
    int32 top = m_box->m_depth - 2;

    int32 left = 1;
    int32 right = m_box->m_width - 2;

    for (int32 j = left; j <= right; j++)
    {
        SetTilesStatus(j, top, 1, 1, 3, false);
        SetTilesStatus(j, 0, 1, 1, 3, false);
    }

    for (int32 j = 0; j <= top; j++)
    {
        SetTilesStatus(left, j, 1, 1, 3, false);
        SetTilesStatus(right, j, 1, 1, 3, false);
    }

    AddGotoPt(left, bottom, 0.0f, 0.0f);
    AddGotoPt(left, top, 0.0f, 0.0f);
    AddGotoPt(right, bottom, 0.0f, 0.0f);
    AddGotoPt(right, top, 0.0f, 0.0f);

    m_style = g_furnitureMan.GetRandomId(4, 0, m_box->m_status);

    Kitchen_FurnishEdges();

    int32 w, d;
    Furniture_c *pFurn = g_furnitureMan.GetFurniture(8, 1, -1, m_box->m_status);
    float lightX = m_box->m_width * 0.5f - pFurn->m_width * 0.5f;
    float lightY = m_box->m_depth * 0.5f - pFurn->m_depth * 0.5f;

    PlaceFurniture(pFurn, (int32)lightX, (int32)lightY, 0.0f, 0, 0, &w, &d, false);
}

void Interior_c::Kitchen_FurnishEdges()
{
    int32 left = 0;
    int32 right = m_box->m_width - 1;

    int32 bottom = 0;
    int32 top = m_box->m_depth - 1;

    int32 w, d;
    bool8 topLeftCornerUnitValid;
    bool8 topRightCornerUnitValid;
    Furniture_c *pFurn = g_furnitureMan.GetFurniture(4, 7, m_style, m_box->m_status);
    topLeftCornerUnitValid = PlaceFurniture(pFurn, left, top, 0.0f, 1, 1, &w, &d, false) != NULL;
    topRightCornerUnitValid = PlaceFurniture(pFurn, right, top, 0.0f, 1, 0, &w, &d, false) != NULL;

    int32 leftTile = MAX(m_box->m_lDoorEnd, m_box->m_lWindowEnd);
    leftTile = MAX(leftTile, 0);

    int32 rightTile = MAX(m_box->m_rDoorEnd, m_box->m_rWindowEnd);
    rightTile = MAX(rightTile, 0);

    int32 leftMin = leftTile;
    int32 rightMin = rightTile;
    if (leftTile == 0 && rightTile == 0)
    {
        leftMin = CGeneral::GetRandomNumberInRange(0, top);
        rightMin = CGeneral::GetRandomNumberInRange(0, top);
    }

    if (leftMin > 0)
        SetTilesStatus(left, bottom, 1, leftMin, 2, false);

    if (rightMin > 0)
        SetTilesStatus(right, bottom, 1, rightMin, 2, false);

    pFurn = g_furnitureMan.GetFurniture(4, 0, m_style, m_box->m_status);
    PlaceFurniture(pFurn, left, leftMin, 0.0f, 1, 1, &w, &d, false);

    pFurn = g_furnitureMan.GetFurniture(4, 2, m_style, m_box->m_status);
    PlaceFurniture(pFurn, right, rightMin, 0.0f, 1, 3, &w, &d, false);

    int32 sinkPos = m_box->m_tWindowStart;

    int32 wallId, startPos;
    if (PlaceFurnitureOnWall(4, 3, m_style, 0.0f, 1, 0, sinkPos, 0, &wallId, &startPos, NULL, NULL, NULL, NULL))
    {
        startPos++;
        AddInteriorInfo(5, startPos, m_box->m_depth - 1.5f, 2, NULL);
    }

    PlaceFurnitureOnWall(4, 5, m_style, 0.0f, 1, -1, -1, 0, &wallId, &startPos, NULL, NULL, NULL, NULL);
    PlaceFurnitureOnWall(4, 4, m_style, 0.0f, 1, -1, -1, 0, &wallId, &startPos, NULL, NULL, NULL, NULL);
    PlaceFurnitureOnWall(4, 6, m_style, 0.0f, 1, -1, -1, 0, &wallId, &startPos, NULL, NULL, NULL, NULL);

    int32 currX, currY;
    pFurn = g_furnitureMan.GetFurniture(4, 1, m_style, m_box->m_status);

    int32 numUnitInfos;
    float unitInfoX[32];
    float unitInfoY[32];
    float unitInfoR[32];
    float unitInfoUsed[32];

    for (int32 i = 0; i < 32; i++)
        unitInfoUsed[i] = 0.0f;

    numUnitInfos = 0;

    for (currY = leftMin + 1; currY < top; currY++)
    {
        if (PlaceFurniture(pFurn, left, currY, 0.0f, 1, 1, &w, &d, false))
        {
            unitInfoX[numUnitInfos] = left + 0.5f;
            unitInfoY[numUnitInfos] = currY + 0.5f;
            unitInfoR[numUnitInfos] = 90.0f;
            numUnitInfos++;
        }
    }

    for (currX = left + 1; currX < right; currX++)
    {
        if (PlaceFurniture(pFurn, currX, top, 0.0f, 1, 0, &w, &d, false))
        {
            unitInfoX[numUnitInfos] = currX + 0.5f;
            unitInfoY[numUnitInfos] = top + 0.5f;
            unitInfoR[numUnitInfos] = 0.0f;
            numUnitInfos++;
        }
    }

    for (currY = rightMin + 1; currY < top; currY++)
    {
        if (PlaceFurniture(pFurn, right, currY, 0.0f, 1, 3, &w, &d, false))
        {
            unitInfoX[numUnitInfos] = right + 0.5f;
            unitInfoY[numUnitInfos] = currY + 0.5f;
            unitInfoR[numUnitInfos] = 270.0f;
            numUnitInfos++;
        }
    }

    Furniture_c *pFurnTv = g_furnitureMan.GetFurniture(4, 10, -1, m_box->m_status);
    if (CGeneral::GetRandomTrueFalse() && topLeftCornerUnitValid)
        PlaceObject(true, pFurnTv, 0.5f, m_box->m_depth - 0.5f, 1.05f, 45.0f);
    else if (topRightCornerUnitValid)
        PlaceObject(true, pFurnTv, m_box->m_width - 0.5f, m_box->m_depth - 0.5f, 1.05f, 315.0f);

    int32 microwaveId;
    int32 toasterId;

    if (numUnitInfos > 0)
    {
        microwaveId = CGeneral::GetRandomNumberInRange(0, numUnitInfos);
        unitInfoUsed[microwaveId] = 1.0f;

        toasterId = CGeneral::GetRandomNumberInRange(0, numUnitInfos);
        int32 tries = 0;
        while (unitInfoUsed[toasterId] == 1.0f && tries < 30)
        {
            toasterId = CGeneral::GetRandomNumberInRange(0, numUnitInfos);
            tries++;
        }

        if (tries == 30)
            toasterId = -1;

        int32 randChance;
        if (m_box->m_status >= 75)
            randChance = CGeneral::GetRandomNumberInRange(0, 20);
        else if (m_box->m_status >= 50)
            randChance = CGeneral::GetRandomNumberInRange(20, 50);
        else
            randChance = CGeneral::GetRandomNumberInRange(50, 100);

        for (int32 i = 0; i < numUnitInfos; i++)
        {
            if (unitInfoUsed[i] == 0.0f)
            {
                if (CGeneral::GetRandomNumberInRange(0, 100) < randChance)
                {
                    Furniture_c *pFurn;
                    if (CGeneral::GetRandomTrueFalse())
                        pFurn = g_furnitureMan.GetFurniture(8, 3, -1, m_box->m_status);
                    else
                        pFurn = g_furnitureMan.GetFurniture(8, 4, -1, m_box->m_status);

                    if (pFurn)
                        PlaceObject(false, pFurn, unitInfoX[i], unitInfoY[i], 1.05f, unitInfoR[i]);
                }
            }
        }

        if (microwaveId != -1)
        {
            Furniture_c *pFurn = g_furnitureMan.GetFurniture(4, 8, -1, m_box->m_status);
            PlaceObject(true, pFurn, unitInfoX[microwaveId], unitInfoY[microwaveId], 1.05f, unitInfoR[microwaveId]);
        }

        if (toasterId != -1)
        {
            Furniture_c *pFurn = g_furnitureMan.GetFurniture(4, 9, -1, m_box->m_status);
            PlaceObject(true, pFurn, unitInfoX[toasterId], unitInfoY[toasterId], 1.05f, unitInfoR[toasterId]);
        }
    }
}
