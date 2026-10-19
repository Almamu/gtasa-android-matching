#include <string.h>
#include "matrix.h"
#include "Quaternion.h"

CMatrix::CMatrix(const CMatrix &m)
{
    m_pRwMat = NULL;
    m_owner = false;
    *this = m;
}

CMatrix &CMatrix::operator=(const CMatrix &m)
{
    memmove(this, &m, 64);
    UpdateRW();
    return *this;
}

CMatrix::CMatrix(const CMatrixSerialize &m)
{
    m_pRwMat = NULL;
    m_owner = false;
    *this = m;
}

CMatrix &CMatrix::operator=(const CMatrixSerialize &m)
{
    memmove(this, &m, 64);
    UpdateRW();
    return *this;
}

CMatrixSerialize &CMatrixSerialize::operator=(const CMatrix &m)
{
    memcpy(this, &m, 64);
    m_pRwMat = 0;
    return *this;
}

CMatrix::CMatrix(RwMatrix *pRwMat, bool owner)
{
    m_pRwMat = NULL;
    Attach(pRwMat, owner);
}

CMatrix::~CMatrix()
{
    if (m_owner && m_pRwMat)
        RwMatrixDestroy(m_pRwMat);
}

void CMatrix::Attach(RwMatrix *pRwMat, bool owner)
{
    if (m_pRwMat && m_owner)
        RwMatrixDestroy(m_pRwMat);
    m_pRwMat = pRwMat;
    m_owner = owner;
    Update();
}

void CMatrix::AttachRW(RwMatrix *pRwMat, bool owner)
{
    if (m_pRwMat && m_owner)
        RwMatrixDestroy(m_pRwMat);
    m_pRwMat = pRwMat;
    m_owner = owner;
    UpdateRW();
}

void CMatrix::Detach()
{
    if (m_pRwMat && m_owner)
        RwMatrixDestroy(m_pRwMat);
    m_pRwMat = NULL;
}

void CMatrix::Update()
{
    UpdateMatrix(m_pRwMat);
}

void CMatrix::UpdateMatrix(RwMatrix *pMatrix)
{
    xx = pMatrix->right.x;
    yx = pMatrix->right.y;
    zx = pMatrix->right.z;
    xy = pMatrix->up.x;
    yy = pMatrix->up.y;
    zy = pMatrix->up.z;
    xz = pMatrix->at.x;
    yz = pMatrix->at.y;
    zz = pMatrix->at.z;
    tx = pMatrix->pos.x;
    ty = pMatrix->pos.y;
    tz = pMatrix->pos.z;
}

void CMatrix::UpdateRW() const
{
    if (m_pRwMat)
        UpdateRwMatrix(m_pRwMat);
}

void CMatrix::UpdateRwMatrix(RwMatrix *pRwMatrix) const
{
    pRwMatrix->right.x = xx;
    pRwMatrix->right.y = yx;
    pRwMatrix->right.z = zx;
    pRwMatrix->up.x = xy;
    pRwMatrix->up.y = yy;
    pRwMatrix->up.z = zy;
    pRwMatrix->at.x = xz;
    pRwMatrix->at.y = yz;
    pRwMatrix->at.z = zz;
    pRwMatrix->pos.x = tx;
    pRwMatrix->pos.y = ty;
    pRwMatrix->pos.z = tz;
    RwMatrixUpdate(pRwMatrix);
}

void CMatrix::CopyOnlyMatrix(const CMatrix &m)
{
    memcpy(this, &m, 64);
}

CMatrix &CMatrix::operator+=(const CMatrix &m)
{
    xx += m.xx;
    xy += m.xy;
    xz += m.xz;
    yx += m.yx;
    yy += m.yy;
    yz += m.yz;
    zx += m.zx;
    zy += m.zy;
    zz += m.zz;
    tx += m.tx;
    ty += m.ty;
    tz += m.tz;
    return *this;
}

void CMatrix::SetUnity()
{
    ResetOrientation();
    tx = 0.0f;
    ty = 0.0f;
    tz = 0.0f;
}

void CMatrix::ResetOrientation()
{
    xx = 1.0f;
    yx = 0.0f;
    zx = 0.0f;
    xy = 0.0f;
    yy = 1.0f;
    zy = 0.0f;
    xz = 0.0f;
    yz = 0.0f;
    zz = 1.0f;
}

void CMatrix::SetScale(float s)
{
    xx = s;
    yx = 0.0f;
    zx = 0.0f;
    xy = 0.0f;
    yy = s;
    zy = 0.0f;
    xz = 0.0f;
    yz = 0.0f;
    zz = s;
    tx = 0.0f;
    ty = 0.0f;
    tz = 0.0f;
}

void CMatrix::SetScale(float sx, float sy, float sz)
{
    xx = sx;
    yx = 0.0f;
    zx = 0.0f;
    xy = 0.0f;
    yy = sy;
    zy = 0.0f;
    xz = 0.0f;
    yz = 0.0f;
    zz = sz;
    tx = 0.0f;
    ty = 0.0f;
    tz = 0.0f;
}

void CMatrix::SetTranslate(float x, float y, float z)
{
    ResetOrientation();
    SetTranslateOnly(x, y, z);
}

void CMatrix::SetTranslateOnly(float x, float y, float z)
{
    tx = x;
    ty = y;
    tz = z;
}

void CMatrix::SetRotateXOnly(float a)
{
    float s = CMaths::Sin(a);
    float c = CMaths::Cos(a);
    xx = 1.0f;
    yx = 0.0f;
    zx = 0.0f;
    xy = 0.0f;
    yy = c;
    zy = s;
    xz = 0.0f;
    yz = -s;
    zz = c;
}

void CMatrix::SetRotateYOnly(float a)
{
    float s = CMaths::Sin(a);
    float c = CMaths::Cos(a);
    xx = c;
    yx = 0.0f;
    zx = -s;
    xy = 0.0f;
    yy = 1.0f;
    zy = 0.0f;
    xz = s;
    yz = 0.0f;
    zz = c;
}

void CMatrix::SetRotateZOnly(float a)
{
    float s = CMaths::Sin(a);
    float c = CMaths::Cos(a);
    xx = c;
    yx = s;
    zx = 0.0f;
    xy = -s;
    yy = c;
    zy = 0.0f;
    xz = 0.0f;
    yz = 0.0f;
    zz = 1.0f;
}

void CMatrix::SetRotateX(float a)
{
    SetRotateXOnly(a);
    tx = 0.0f;
    ty = 0.0f;
    tz = 0.0f;
}

void CMatrix::SetRotateY(float a)
{
    SetRotateYOnly(a);
    tx = 0.0f;
    ty = 0.0f;
    tz = 0.0f;
}

void CMatrix::SetRotateZ(float a)
{
    SetRotateZOnly(a);
    tx = 0.0f;
    ty = 0.0f;
    tz = 0.0f;
}

void CMatrix::SetRotate(float ax, float ay, float az)
{
    float sX = CMaths::Sin(ax), cX = CMaths::Cos(ax);
    float sY = CMaths::Sin(ay), cY = CMaths::Cos(ay);
    float sZ = CMaths::Sin(az), cZ = CMaths::Cos(az);
    xx = cZ * cY - (sZ * sX) * sY;
    yx = (cZ * sX) * sY + sZ * cY;
    zx = -cX * sY;
    xy = -sZ * cX;
    yy = cZ * cX;
    zy = sX;
    xz = (sZ * sX) * cY + cZ * sY;
    yz = sZ * sY - (cZ * sX) * cY;
    zz = cX * cY;
    tx = 0.0f;
    ty = 0.0f;
    tz = 0.0f;
}

void CMatrix::SetRotate(const CQuaternion &q)
{
    float x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z;
    float xx2 = q.x * x2, xy2 = q.x * y2, xz2 = q.x * z2;
    float yy2 = q.y * y2, yz2 = q.y * z2, zz2 = q.z * z2;
    float wx2 = q.w * x2, wy2 = q.w * y2, wz2 = q.w * z2;
    xx = 1.0f - (yy2 + zz2);
    yx = xy2 + wz2;
    zx = xz2 - wy2;
    xy = xy2 - wz2;
    yy = 1.0f - (xx2 + zz2);
    zy = yz2 + wx2;
    xz = xz2 + wy2;
    yz = yz2 - wx2;
    zz = 1.0f - (xx2 + yy2);
}

void CMatrix::RotateX(float a)
{
    float s = CMaths::Sin(a);
    float c = CMaths::Cos(a);
    float y, z;
    y = yx; z = zx;
    yx = c * y - s * z;
    zx = s * y + c * z;
    y = yy; z = zy;
    yy = c * y - s * z;
    zy = s * y + c * z;
    y = yz; z = zz;
    yz = c * y - s * z;
    zz = s * y + c * z;
    y = ty; z = tz;
    ty = c * y - s * z;
    tz = s * y + c * z;
}

void CMatrix::RotateY(float a)
{
    float c = CMaths::Cos(a);
    float s = CMaths::Sin(a);
    float x, z;
    x = xx; z = zx;
    xx = c * x + s * z;
    zx = c * z - s * x;
    x = xy; z = zy;
    xy = c * x + s * z;
    zy = c * z - s * x;
    x = xz; z = zz;
    xz = c * x + s * z;
    zz = c * z - s * x;
    x = tx; z = tz;
    tx = c * x + s * z;
    tz = c * z - s * x;
}

void CMatrix::RotateZ(float a)
{
    float s = CMaths::Sin(a);
    float c = CMaths::Cos(a);
    float x, y;
    x = xx; y = yx;
    xx = c * x - s * y;
    yx = s * x + c * y;
    x = xy; y = yy;
    xy = c * x - s * y;
    yy = s * x + c * y;
    x = xz; y = yz;
    xz = c * x - s * y;
    yz = s * x + c * y;
    x = tx; y = ty;
    tx = c * x - s * y;
    ty = s * x + c * y;
}

void CMatrix::Rotate(float ax, float ay, float az)
{
    CMatrix rot;
    rot.SetRotate(ax, ay, az);
    *this = rot * *this;
}

void CMatrix::Reorthogonalise()
{
    CVector &r = *(CVector *)&xx;
    CVector &f = GetForward();
    CVector &u = GetUp();
    u = CrossProduct(r, f);
    u.Normalise();
    r = CrossProduct(f, u);
    r.Normalise();
    f = CrossProduct(u, r);
}

void CMatrix::ForceUpVector(CVector NewUp)
{
    CVector &r = *(CVector *)&xx;
    CVector &f = GetForward();
    CVector &u = GetUp();
    r = CrossProduct(f, NewUp);
    f = CrossProduct(NewUp, r);
    u = NewUp;
}

void CMatrix::CheckIntegrity()
{
}

CMatrix Invert(const CMatrix &m)
{
    CMatrix inv;
    return Invert(m, inv);
}

RwMatrix *CMatrix::CopyToRwMatrix(RwMatrix *pMatrix) const
{
    pMatrix->right = *(const RwV3d *)&xx;
    pMatrix->up = *(const RwV3d *)&xy;
    pMatrix->at = *(const RwV3d *)&xz;
    pMatrix->pos = *(const RwV3d *)&tx;
    RwMatrixUpdate(pMatrix);
    return pMatrix;
}

CMatrix &Invert(const CMatrix &m, CMatrix &output)
{
    output.tx = output.ty = output.tz = 0.0f;
    output.xx = m.xx;
    output.yx = m.xy;
    output.zx = m.xz;
    output.xy = m.yx;
    output.yy = m.yy;
    output.zy = m.yz;
    output.xz = m.zx;
    output.yz = m.zy;
    output.zz = m.zz;
    output.tx += output.xx * m.tx;
    output.ty += output.yx * m.tx;
    output.tz += output.zx * m.tx;
    output.tx += output.xy * m.ty;
    output.ty += output.yy * m.ty;
    output.tz += output.zy * m.ty;
    output.tx += output.xz * m.tz;
    output.ty += output.yz * m.tz;
    output.tz += output.zz * m.tz;
    output.tx = -output.tx;
    output.ty = -output.ty;
    output.tz = -output.tz;
    return output;
}

CMatrix operator*(const CMatrix &m1, const CMatrix &m2)
{
    CMatrix out;
    out.xx = m1.xx * m2.xx + m1.xy * m2.yx + m1.xz * m2.zx;
    out.yx = m1.yx * m2.xx + m1.yy * m2.yx + m1.yz * m2.zx;
    out.zx = m1.zx * m2.xx + m1.zy * m2.yx + m1.zz * m2.zx;
    out.xy = m1.xx * m2.xy + m1.xy * m2.yy + m1.xz * m2.zy;
    out.yy = m1.yx * m2.xy + m1.yy * m2.yy + m1.yz * m2.zy;
    out.zy = m1.zx * m2.xy + m1.zy * m2.yy + m1.zz * m2.zy;
    out.xz = m1.xx * m2.xz + m1.xy * m2.yz + m1.xz * m2.zz;
    out.yz = m1.yx * m2.xz + m1.yy * m2.yz + m1.yz * m2.zz;
    out.zz = m1.zx * m2.xz + m1.zy * m2.yz + m1.zz * m2.zz;
    out.tx = m1.xx * m2.tx + m1.xy * m2.ty + m1.xz * m2.tz + m1.tx;
    out.ty = m1.yx * m2.tx + m1.yy * m2.ty + m1.yz * m2.tz + m1.ty;
    out.tz = m1.zx * m2.tx + m1.zy * m2.ty + m1.zz * m2.tz + m1.tz;
    return out;
}

CMatrix operator+(const CMatrix &m1, const CMatrix &m2)
{
    CMatrix out;
    *(CVector *)&out.xx = *(const CVector *)&m1.xx + *(const CVector *)&m2.xx;
    *(CVector *)&out.xy = *(const CVector *)&m1.xy + *(const CVector *)&m2.xy;
    *(CVector *)&out.xz = *(const CVector *)&m1.xz + *(const CVector *)&m2.xz;
    *(CVector *)&out.tx = *(const CVector *)&m1.tx + *(const CVector *)&m2.tx;
    return out;
}

void CCompressedMatrixNotAligned::DecompressIntoFullMatrix(CMatrix &Matrix)
{
    Matrix.xx = Matrix_xx / 127.0f;
    Matrix.yx = Matrix_yx / 127.0f;
    Matrix.zx = Matrix_zx / 127.0f;
    Matrix.xy = Matrix_xy / 127.0f;
    Matrix.yy = Matrix_yy / 127.0f;
    Matrix.zy = Matrix_zy / 127.0f;
    CVector up = CrossProduct(Matrix.GetRight(), Matrix.GetForward());
    Matrix.xz = up.x;
    Matrix.yz = up.y;
    Matrix.zz = up.z;
    Matrix.tx = CoorX;
    Matrix.ty = CoorY;
    Matrix.tz = CoorZ;
    Matrix.Reorthogonalise();
}

void CCompressedMatrixNotAligned::CompressFromFullMatrix(CMatrix &Matrix)
{
    Matrix_xx = (Int8)(Matrix.xx * 127.0f);
    Matrix_yx = (Int8)(Matrix.yx * 127.0f);
    Matrix_zx = (Int8)(Matrix.zx * 127.0f);
    Matrix_xy = (Int8)(Matrix.xy * 127.0f);
    Matrix_yy = (Int8)(Matrix.yy * 127.0f);
    Matrix_zy = (Int8)(Matrix.zy * 127.0f);
    CoorX = Matrix.tx;
    CoorY = Matrix.ty;
    CoorZ = Matrix.tz;
}
