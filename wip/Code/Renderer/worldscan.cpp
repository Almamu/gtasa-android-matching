// Waiting in wip/: 2 of 3 functions match (CalcNewDeltaVal, SetExtraRectangleToScan). Left:
// - ScanWorld: 2440 bytes against 2412. The algorithm is complete (hull by gift wrapping, then the row scan),
//   with the line order taken from the DWARF's inlined call lines. The original keeps Floor(lowestY) and
//   Floor(highestY) as floats across the left edge walk and converts them after it; ours converts them before
//   the walk, and the register allocation and spills diverge from there. The hull loop's blocks are also
//   placed differently (the original duplicates the NumPoints >= 1 guard).
#include "worldscan.h"
#include "../Core/General.h"
#include "../Maths/Maths.h"
#include <math.h>

Int32 NumExtraBlocks;
Int32 ExtraBlocksX[4];
Int32 ExtraBlocksY[4];

float CalcNewDeltaVal(RwV2d *pStartPoint, RwV2d *pEndPoint)
{
    float delta = (pEndPoint->x - pStartPoint->x) / (pEndPoint->y - pStartPoint->y);

    if (!isfinite(delta))
        delta = 0.0f;

    return delta;
}

void CWorldScan::ScanWorld(RwV2d *Points, Int32 NumPoints, void (*HitFunc)(Int32, Int32))
{
    bool bFrustumPointAllreadyFound[5] = {false, false, false, false, false};
    Int32 C, C2, C3, NumHullPoints;
    RwV2d HullPoints[5];

    // remove points that are on top of each other
    for (C = 0; C < NumPoints - 1; C++)
    {
        for (C2 = C + 1; C2 < NumPoints; C2++)
        {
            if (Points[C].x == Points[C2].x && Points[C].y == Points[C2].y)
            {
                NumPoints--;

                for (C3 = C2; C3 < NumPoints; C3++)
                {
                    Points[C3].x = Points[C3 + 1].x;
                    Points[C3].y = Points[C3 + 1].y;
                }

                C2--;
            }
        }
    }

    // find the convex hull, starting with the point with the smallest y
    Int32 CurrentIndex = 0;
    float SmallestY = Points[0].y;

    for (C = 1; C < NumPoints; C++)
    {
        if (Points[C].y < SmallestY)
        {
            SmallestY = Points[C].y;
            CurrentIndex = C;
        }
    }

    HullPoints[0].x = Points[CurrentIndex].x;
    HullPoints[0].y = Points[CurrentIndex].y;
    bFrustumPointAllreadyFound[CurrentIndex] = true;
    NumHullPoints = 1;

    float CurrentAngle = 0.0f;

    while (true)
    {
        float SmallestAngleDiff = 99999.9f;
        Int32 CandidateIndex;

        for (C = 0; C < NumPoints; C++)
        {
            if (C != CurrentIndex)
            {
                float Angle =
                    CGeneral::GetATanOfXY(Points[C].x - Points[CurrentIndex].x, Points[C].y - Points[CurrentIndex].y);
                float AngleDiff = Angle - CurrentAngle;
                while (AngleDiff < 0.0f)
                    AngleDiff += TWOPI;
                while (AngleDiff >= TWOPI)
                    AngleDiff -= TWOPI;
                if (AngleDiff < SmallestAngleDiff)
                {
                    SmallestAngleDiff = AngleDiff;
                    CandidateIndex = C;
                }
            }
        }

        if (bFrustumPointAllreadyFound[CandidateIndex])
            break;

        HullPoints[NumHullPoints].x = Points[CandidateIndex].x;
        HullPoints[NumHullPoints].y = Points[CandidateIndex].y;
        bFrustumPointAllreadyFound[CandidateIndex] = true;
        NumHullPoints++;
        CurrentAngle += SmallestAngleDiff;
        CurrentIndex = CandidateIndex;
    }

    if (NumHullPoints < 3)
        return;

    // scan the hull
    int32 lowest = 0, highest = 0;
    int32 left, right, nextLeft, nextRight;
    float lowestY = HullPoints[0].y;
    float highestY = HullPoints[0].y;
    int32 iLowestY, iHighestY;
    float leftDelta, rightDelta;
    float leftValue, rightValue;
    int32 tempLeftValue, tempRightValue;
    int32 count;
    float difference;
    int32 i;

    for (i = 1; i < NumHullPoints; i++)
    {
        if (HullPoints[i].y < lowestY)
        {
            lowest = i;
            lowestY = HullPoints[i].y;
        }
        else if (HullPoints[i].y > highestY)
        {
            highest = i;
            highestY = HullPoints[i].y;
        }
    }

    iLowestY = CMaths::Floor(lowestY);
    iHighestY = CMaths::Floor(highestY);

    nextLeft = lowest;
    count = 1;
    tempLeftValue = 9999;
    do
    {
        left = nextLeft;
        nextLeft = left - 1;
        if (nextLeft < 0)
            nextLeft = NumHullPoints - 1;
        if (HullPoints[left].x < tempLeftValue)
            tempLeftValue = CMaths::Floor(HullPoints[left].x);
    } while ((int32)CMaths::Floor(HullPoints[left].y) == (int32)CMaths::Floor(HullPoints[nextLeft].y) &&
             count++ < NumHullPoints);

    nextRight = lowest;
    count = 1;
    tempRightValue = -9999;
    do
    {
        right = nextRight;
        nextRight = right + 1;
        if (nextRight == NumHullPoints)
            nextRight = 0;
        if (HullPoints[right].x > tempRightValue)
            tempRightValue = CMaths::Floor(HullPoints[right].x);
    } while ((int32)CMaths::Floor(HullPoints[right].y) == (int32)CMaths::Floor(HullPoints[nextRight].y) &&
             count++ < NumHullPoints);

    difference = CMaths::Ceil(HullPoints[right].y) - HullPoints[right].y;
    rightDelta = CalcNewDeltaVal(&HullPoints[right], &HullPoints[nextRight]);
    rightValue = HullPoints[right].x + difference * rightDelta;
    difference = CMaths::Ceil(HullPoints[left].y) - HullPoints[left].y;
    leftDelta = CalcNewDeltaVal(&HullPoints[left], &HullPoints[nextLeft]);
    leftValue = HullPoints[left].x + difference * leftDelta;

    if (iLowestY != iHighestY)
    {
        if (leftDelta < 0.0f)
            tempLeftValue = MIN(tempLeftValue, (int32)CMaths::Floor(leftValue));
        if (rightDelta >= 0.0f)
            tempRightValue = MAX(tempRightValue, (int32)CMaths::Floor(rightValue));
    }

    i = iLowestY;
    while (i <= iHighestY)
    {
        for (C = tempLeftValue; C <= tempRightValue; C++)
        {
            HitFunc(C, i);

            for (Int32 Ex = 0; Ex < NumExtraBlocks; Ex++)
            {
                if (ExtraBlocksX[Ex] == C && ExtraBlocksY[Ex] == i)
                {
                    for (Int32 R = Ex; R < NumExtraBlocks - 1; R++)
                    {
                        ExtraBlocksX[R] = ExtraBlocksX[R + 1];
                        ExtraBlocksY[R] = ExtraBlocksY[R + 1];
                    }
                    NumExtraBlocks--;
                    Ex = 4;
                }
            }
        }

        rightValue += rightDelta;
        leftValue += leftDelta;
        i++;

        if (i == (int32)CMaths::Floor(HullPoints[nextLeft].y))
        {
            if (i == iHighestY)
            {
                if (leftDelta < 0.0f)
                {
                    do
                    {
                        tempLeftValue = CMaths::Floor(HullPoints[nextLeft].x);
                        left = nextLeft;
                        nextLeft = left - 1;
                        if (nextLeft < 0)
                            nextLeft = NumHullPoints - 1;
                    } while (tempLeftValue > CMaths::Floor(HullPoints[nextLeft].x));
                }
                else
                {
                    tempLeftValue = CMaths::Floor(leftValue - leftDelta);
                }
            }
            else
            {
                if (leftDelta < 0.0f)
                    tempLeftValue = CMaths::Floor(HullPoints[nextLeft].x);
                else
                    tempLeftValue = CMaths::Floor(leftValue - leftDelta);

                do
                {
                    left = nextLeft;
                    nextLeft = left - 1;
                    if (nextLeft < 0)
                        nextLeft = NumHullPoints - 1;
                    tempLeftValue = MIN(tempLeftValue, (int32)CMaths::Floor(HullPoints[left].x));
                } while ((int32)CMaths::Floor(HullPoints[nextLeft].y) == i);

                leftDelta = CalcNewDeltaVal(&HullPoints[left], &HullPoints[nextLeft]);
                difference = CMaths::Ceil(HullPoints[left].y) - HullPoints[left].y;
                leftValue = HullPoints[left].x + difference * leftDelta;

                if (leftDelta < 0.0f)
                    tempLeftValue = MIN(tempLeftValue, (int32)CMaths::Floor(leftValue));
            }
        }
        else
        {
            if (leftDelta < 0.0f)
                tempLeftValue = CMaths::Floor(leftValue);
            else
                tempLeftValue = CMaths::Floor(leftValue - leftDelta);
        }

        if (i == (int32)CMaths::Floor(HullPoints[nextRight].y))
        {
            if (i == iHighestY)
            {
                if (rightDelta >= 0.0f)
                {
                    do
                    {
                        tempRightValue = CMaths::Floor(HullPoints[nextRight].x);
                        right = nextRight;
                        nextRight = right + 1;
                        if (nextRight == NumHullPoints)
                            nextRight = 0;
                    } while (tempRightValue < CMaths::Floor(HullPoints[nextRight].x));
                }
                else
                {
                    tempRightValue = CMaths::Floor(rightValue - rightDelta);
                }
            }
            else
            {
                if (rightDelta >= 0.0f)
                    tempRightValue = CMaths::Floor(HullPoints[nextRight].x);
                else
                    tempRightValue = CMaths::Floor(rightValue - rightDelta);

                do
                {
                    right = nextRight;
                    nextRight = right + 1;
                    if (nextRight == NumHullPoints)
                        nextRight = 0;
                    tempRightValue = MAX(tempRightValue, (int32)CMaths::Floor(HullPoints[right].x));
                } while ((int32)CMaths::Floor(HullPoints[nextRight].y) == i);

                rightDelta = CalcNewDeltaVal(&HullPoints[right], &HullPoints[nextRight]);
                difference = CMaths::Ceil(HullPoints[right].y) - HullPoints[right].y;
                rightValue = HullPoints[right].x + difference * rightDelta;

                if (rightDelta >= 0.0f)
                    tempRightValue = MAX(tempRightValue, (int32)CMaths::Floor(rightValue));
            }
        }
        else
        {
            if (rightDelta >= 0.0f)
                tempRightValue = CMaths::Floor(rightValue);
            else
                tempRightValue = CMaths::Floor(rightValue - rightDelta);
        }
    }

    for (Int32 E = 0; E < NumExtraBlocks; E++)
    {
        HitFunc(ExtraBlocksX[E], ExtraBlocksY[E]);
    }

    NumExtraBlocks = 0;
}

void CWorldScan::SetExtraRectangleToScan(float MinX, float MaxX, float MinY, float MaxY)
{
    Int32 X, Y;

    for (X = CMaths::Floor(MinX); X < (Int32)CMaths::Ceil(MaxX); X++)
    {
        for (Y = CMaths::Floor(MinY); Y < (Int32)CMaths::Ceil(MaxY); Y++)
        {
            ExtraBlocksX[NumExtraBlocks] = X;
            ExtraBlocksY[NumExtraBlocks] = Y;
            NumExtraBlocks++;
        }
    }
}
