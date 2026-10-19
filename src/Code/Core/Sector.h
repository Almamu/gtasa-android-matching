#pragma once

#include "PtrList.h"

class CPtrListDoubleLink;
class CPtrListSingleLink;

class CSector
{
protected:
    CPtrListSingleLink m_buildingPtrListArray;
    CPtrListDoubleLink m_dummyPtrListArray;
public:
    CPtrListSingleLink &GetOverlapBuildingPtrList();
    CPtrListDoubleLink &GetOverlapDummyPtrList();
};

class CRepeatSector
{
protected:
    CPtrListDoubleLink m_ptrListArray[3];
public:
    CPtrListDoubleLink *GetPtrListArray();
    CPtrListDoubleLink &GetOverlapVehiclePtrList();
    CPtrListDoubleLink &GetOverlapPedPtrList();
    CPtrListDoubleLink &GetOverlapObjectPtrList();
};
