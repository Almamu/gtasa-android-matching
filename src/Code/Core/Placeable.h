#pragma once

#include "dma.h"
#include "../Maths/Vector.h"
#include "../Maths/matrix.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"
#include "../../RWMBR/SDK/src/plcore/batypes.h"

class CMatrix;
class CMatrixLink;
class CPlaceable;
class CSimpleTransform;
class CVector;

class CSimpleTransform
{
    CVector m_translate;
    float m_heading;
public:
    CSimpleTransform();
    explicit CSimpleTransform(const CMatrix &);
    const CVector &GetTranslate() const { return m_translate; }
    CVector &GetTranslate() { return m_translate; }
    void SetTranslate(float x, float y, float z)
    {
        m_translate.x = x;
        m_translate.y = y;
        m_translate.z = z;
    }
    void SetTranslate(const CVector &);
    float GetHeading() const { return m_heading; }
    float GetReverseHeading() const;
    void SetHeading(float heading) { m_heading = heading; }
    void Invert(const CSimpleTransform &orig);
    void UpdateMatrix(CMatrix *pMatrix) const;
    void UpdateRwMatrix(RwMatrix *pMatrix) const;
    CVector GetRight() const { return CVector(CMaths::Cos(m_heading), CMaths::Sin(m_heading), 0.0f); }
    CVector GetForward() const { return CVector(-CMaths::Sin(m_heading), CMaths::Cos(m_heading), 0.0f); }
    CVector GetUp() const;
};

class CPlaceable
{
public:
    CSimpleTransform m_transform;
    CMatrix *m_pMat;
    CPlaceable();
    virtual ~CPlaceable();  // vtable 0
    void SetMatrix(const CMatrix &mat);
    CMatrix &GetMatrix()
    {
        if (!m_pMat)
        {
            AllocateMatrix();
            m_transform.UpdateMatrix(m_pMat);
        }
        return *m_pMat;
    }
    bool HasFullTransform() const;
    void SetPosition(float x, float y, float z)
    {
        if (m_pMat)
        {
            m_pMat->tx = x;
            m_pMat->ty = y;
            m_pMat->tz = z;
        }
        else
            m_transform.SetTranslate(x, y, z);
    }
    void SetPosition(const CVector &vec) { SetPosition(vec.x, vec.y, vec.z); }
    const CVector &GetPosition() const { return m_pMat ? m_pMat->GetTranslate() : m_transform.GetTranslate(); }
    CVector &GetPosition() { return m_pMat ? m_pMat->GetTranslate() : m_transform.GetTranslate(); }
    void SetOrientation(float ax, float ay, float az);
    void SetOrientation(const CVector &);
    float GetRoll() const;
    float GetHeading() const { return m_pMat ? CMaths::ATan2(-m_pMat->xy, m_pMat->yy) : m_transform.GetHeading(); }
    float GetReverseHeading() const;
    void SetHeading(float new_heading)
    {
        if (m_pMat)
            m_pMat->SetRotateZOnly(new_heading);
        else
            m_transform.SetHeading(new_heading);
    }
    void SetPitch(float);
    CVector GetRight() const { return m_pMat ? *(CVector *)&m_pMat->xx : m_transform.GetRight(); }
    CVector GetForward() const { return m_pMat ? m_pMat->GetForward() : m_transform.GetForward(); }
    CVector GetUp() const;
    Bool8 IsWithinArea(float x1, float y1, float x2, float y2) const;
    Bool8 IsWithinArea(float x1, float y1, float z1, float x2, float y2, float z2) const;
    void TransformIntoWorldSpace(RwV3d &result, const RwV3d &vec) const;
    RwV3d TransformIntoWorldSpace(const RwV3d &vec) const;
    static void InitMatrixArray();
    static void ShutdownMatrixArray();
    void AllocateStaticMatrix();
    void FreeStaticMatrix();
    void AllocateMatrix();
    void RemoveMatrix();
};

class CMatrixLink
{
public:
    CMatrix matrix;
    CPlaceable *pPlaceable;
private:
    CMatrixLink *m_pPrev;
    CMatrixLink *m_pNext;
public:
    void Insert(CMatrixLink *pLink);
    void Remove();
    CMatrixLink *GetPrevious() const;
    CMatrixLink *GetNext() const;
};

class CMatrixLinkList
{
public:
    CMatrixLink m_firstLink1;
    CMatrixLink m_lastLink1;
    CMatrixLink m_firstLink2;
    CMatrixLink m_lastLink2;
    CMatrixLink m_firstFreeLink;
    CMatrixLink m_lastFreeLink;
    CMatrixLink *m_pStore;
    CMatrixLinkList();
    void Init(int32 size);
    void Shutdown();
    CMatrixLink *AddToList1();
    CMatrixLink *AddToList2();
    void MoveToFreeList(CMatrixLink *pLink);
    void MoveToList1(CMatrixLink *pLink);
    void MoveToList2(CMatrixLink *pLink);
    CMatrixLink *GetFirstInList1();
    CMatrixLink *GetLastInList1();
    CMatrixLink *GetFirstInList2();
    CMatrixLink *GetLastInList2();
    int32 GetNumFree();
    int32 GetNumUsed1();
    int32 GetNumUsed2();
};
