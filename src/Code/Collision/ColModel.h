#pragma once

#include <stddef.h>
#include "ColBox.h"
#include "ColSphere.h"
#include "CompressedFloat.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Templates/LinkList.h"

class CBox;
class CColBox;
class CColDisk;
class CColLine;
class CColModel;
struct CColModelSection;
class CColSphere;
class CColTriangle;
class CColTrianglePlane;
class CCollisionData;
class CSphere;
class CVector;

class CBoundingBox
{
    CBox m_boxBound;
    CSphere m_sphereBound;
public:
    CBoundingBox();
    const CSphere &GetBoundSphere() const;
    CSphere &GetBoundSphere();
    void SetBoundRadius(float r);
    float GetBoundRadius() const { return m_sphereBound.m_fRadius; }
    void SetBoundOffset(const CVector &v);
    const CVector &GetBoundOffset() const;
    const CBox &GetBoundBox() const;
    CBox &GetBoundBox();
    const CVector &GetBoundBoxMin() const { return m_boxBound.m_vecMin; }
    const CVector &GetBoundBoxMax() const { return m_boxBound.m_vecMax; }
    void SetBoundBoxMin(const CVector &vec);
    void SetBoundBoxMax(const CVector &vec);
    void SetBoundBoxMinZ(float fMinZ);
    void SetBoundBoxMaxZ(float fMaxZ);
};

struct CColModelSection
{
    CBox bb;
    int16 startIndex;
    int16 endIndex;
};

class CCollisionData
{
public:
    int16 m_nNoOfSpheres;
    int16 m_nNoOfBoxes;
    int16 m_nNoOfTriangles;
    union
    {
        int8 m_nNoOfLines;
        int8 m_nNoOfDisks;
    };
    uint8 m_useDisksNotLines : 1;
    uint8 m_useColModelSections : 1;
    uint8 m_hasShadowTris : 1;
    CColSphere *m_pSphereArray;
    CColBox *m_pBoxArray;
    union
    {
        CColLine *m_pLineArray;
        CColDisk *m_pDiskArray;
    };
    CollisionVector *m_pTriCompressedVectorArray;
    CColTriangle *m_pTriangleArray;
    CColTrianglePlane *m_pTrianglePlaneArray;
    int32 m_nNoOfShadTriangles;
    int32 m_nNoOfShadTriangleVerts;
    CollisionVector *m_pTriCompressedShadVectorArray;
    CColTriangle *m_pShadTriangleArray;
    int32 *m_modelSec;
    CCollisionData();
    CCollisionData &Copy(const CCollisionData &cCol);
    void RemoveCollisionVolumes();
    int32 GetNoOfLines();
    CColLine &GetLine(int32 index);
    int32 GetNoOfDisks();
    CColDisk &GetDisk(int32 index);
    int32 GetNoOfSpheres();
    CColSphere &GetSphere(int32 index);
    void GetTrianglePoint(CVector &pt, int32 index) const;
    void GetShadTrianglePoint(CVector &pt, int32 index) const;
    void CalculateTrianglePlanes();
    void RemoveTrianglePlanes();
    void SetLinkPtr(CLink<CCollisionData *> *pLink);
    CLink<CCollisionData *> *GetLinkPtr();
    int32 GetNoOfColModelSections();
    const CColModelSection &GetColModelSection(int32 i);
    int32 GetNoVectors() const;
    int32 GetNoShadVectors() const;
};

class CColModel : public CBoundingBox
{
public:
    uint8 m_level;
    uint8 m_hasCollisionVolumes : 1;
    uint8 m_useSingleAlloc : 1;
    uint8 m_deleteUncompressed : 1;
    CCollisionData *m_pColData;
    CColModel();
    ~CColModel();
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    CColModel &operator=(const CColModel &cCol);
    void AllocateData();
    void AllocateData(int32 numSpheres, int32 numBoxes, int32 numLines, int32 numVertices, int32 numTriangles, bool bUseDisksNotLines);
    void AllocateData(int32 size);
    void RemoveCollisionVolumes();
    CCollisionData *GetCollisionData();
    const CCollisionData *GetCollisionData() const;
    void CalculateTrianglePlanes();
    void RemoveTrianglePlanes();
    void SetLevel(uint8 level);
    uint8 GetLevel();
    void MakeMultipleAlloc();
};
