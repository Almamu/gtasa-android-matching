#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Peds/PedType.h"

class CNodeAddress;
class CScriptRoadBlock;
class CVector;
class CVehicle;

class CScriptRoadBlock
{
public:
    CVector Coors1;
    CVector Coors2;
    bool8 bActive;
    bool8 bSafeToCreate;
    bool8 bGangRoadBlock;
};

class CRoadBlocks
{
public:
    static Int32 NumRoadBlocks;
    static CNodeAddress RoadBlockNodes[325];
    static UInt8 InOrOut[325];
    static CScriptRoadBlock aScriptRoadBlocks[16];
    static bool bGenerateDynamicRoadBlocks;
    static void Init();
    static void GenerateFile();
    static void GenerateRoadBlocks();
    static bool GenerateRoadBlockPedsForCar(CVehicle *pVehicle, int nOrientationToCar, ePedType pedType);
    static void CreateRoadBlockBetween2Points(CVector Point1, CVector Point2, Bool bGangRoadBlock);
    static void RegisterScriptRoadBlock(CVector ArgCoors1, CVector ArgCoors2, bool bGangRoadBlock);
    static void ClearScriptRoadBlocks();
private:
    static bool GetRoadBlockNodeInfo(CNodeAddress Node, float &Width, CVector &VecAlongRoadBlock);
    static bool ClearSpaceForRoadBlockObject(CVector BoxMinTrans, CVector BoxMaxTrans);
};
