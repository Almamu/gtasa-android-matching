#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Peds/PedType.h"

class CNodeAddress;
class CScriptRoadBlock;
class CVector;
class CVehicle;

// RoadBlockNodes' and aScriptRoadBlocks' sizes. Names ours, not the original's (unconfirmed): the DWARF only has the
// arrays' bounds
#define NUMROADBLOCKS 325
#define NUMSCRIPTROADBLOCKS 16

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
    static CNodeAddress RoadBlockNodes[NUMROADBLOCKS];
    static UInt8 InOrOut[NUMROADBLOCKS];
    static CScriptRoadBlock aScriptRoadBlocks[NUMSCRIPTROADBLOCKS];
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
