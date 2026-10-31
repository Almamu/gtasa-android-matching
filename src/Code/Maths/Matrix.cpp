#include <string.h>
#include "matrix.h"
#include "Quaternion.h"

// Definitions are in the original's source order (its DWARF line numbers): LLVM keeps functions in the order
// they're first referenced, so the order decides the layout.

CMatrix::CMatrix(const CMatrix &m)
{
    m_pRwMat = NULL;
    m_owner = false;
    *this = m;
}

CMatrix::CMatrix(const CMatrixSerialize &m)
{
    m_pRwMat = NULL;
    m_owner = false;
    *this = m;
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

CMatrix &CMatrix::operator=(const CMatrix &m)
{
    // memmove, not CopyOnlyMatrix or memcpy (#204): the copy is one statement here (line 176, column 2) with no
    // inlined CopyOnlyMatrix record, and only memmove's lowering chains every store after every load (all four
    // vld1s come first, here and in the copy constructor; memcpy's stores interleave with them)
    memmove(this, &m, 64);
    UpdateRW();
    return *this;
}

CMatrix &CMatrix::operator=(const CMatrixSerialize &m)
{
    // memmove, as in operator=(const CMatrix &)
    memmove(this, &m, 64);
    UpdateRW();
    return *this;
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
    float cY = CMaths::Cos(ay), sY = CMaths::Sin(ay);
    float sZ = CMaths::Sin(az), cZ = CMaths::Cos(az);
    float sXsZ = sX * sZ;
    float sXcZ = sX * cZ;
    xx = cY * cZ - sY * sXsZ;
    yx = cY * sZ + sY * sXcZ;
    zx = -cX * sY;
    xy = -cX * sZ;
    yy = cX * cZ;
    zy = sX;
    xz = sY * cZ + cY * sXsZ;
    yz = sY * sZ - cY * sXcZ;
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
    float c = CMaths::Cos(a);
    float s = CMaths::Sin(a);
    float oyx = yx;
    float oyy = yy;
    float oyz = yz;
    float oty = ty;
    float ozx = zx;
    float ozy = zy;
    float ozz = zz;
    float otz = tz;
    yx = c * oyx - s * ozx;
    zx = c * ozx + s * oyx;
    yy = c * oyy - s * ozy;
    zy = c * ozy + s * oyy;
    yz = c * oyz - s * ozz;
    zz = c * ozz + s * oyz;
    ty = c * oty - s * otz;
    tz = c * otz + s * oty;
}

void CMatrix::RotateY(float a)
{
    // FAKEMATCH: reading the x components between the Cos and Sin calls gives the original's operand order (see
    // docs/headers.md, Reassociate ranks); RotateX and RotateZ read everything after both calls
    float c = CMaths::Cos(a);
    float oxx = xx;
    float oxy = xy;
    float oxz = xz;
    float otx = tx;
    float s = CMaths::Sin(a);
    float ozx = zx;
    float ozy = zy;
    float ozz = zz;
    float otz = tz;
    xx = c * oxx + s * ozx;
    zx = c * ozx - s * oxx;
    xy = c * oxy + s * ozy;
    zy = c * ozy - s * oxy;
    xz = c * oxz + s * ozz;
    zz = c * ozz - s * oxz;
    tx = c * otx + s * otz;
    tz = c * otz - s * otx;
}

void CMatrix::RotateZ(float a)
{
    float c = CMaths::Cos(a);
    float s = CMaths::Sin(a);
    float oxx = xx;
    float oxy = xy;
    float oxz = xz;
    float otx = tx;
    float oyx = yx;
    float oyy = yy;
    float oyz = yz;
    float oty = ty;
    xx = c * oxx - s * oyx;
    yx = c * oyx + s * oxx;
    xy = c * oxy - s * oyy;
    yy = c * oyy + s * oxy;
    xz = c * oxz - s * oyz;
    yz = c * oyz + s * oxz;
    tx = c * otx - s * oty;
    ty = c * oty + s * otx;
}

void CMatrix::Rotate(float ax, float ay, float az)
{
    // The DWARF's locals: the rotation in mat, the product in tmp, then stored
    float cax = CMaths::Cos(ax);
    float sax = CMaths::Sin(ax);
    float cay = CMaths::Cos(ay);
    float say = CMaths::Sin(ay);
    float caz = CMaths::Cos(az);
    float saz = CMaths::Sin(az);

    float saz_x_sax = saz * sax;
    float caz_x_sax = caz * sax;

    float mat[9];
    mat[0] = cay * caz - saz_x_sax * say;
    mat[1] = cay * saz + caz_x_sax * say;
    mat[2] = -say * cax;
    mat[3] = -saz * cax;
    mat[4] = cax * caz;
    mat[5] = sax;
    mat[6] = say * caz + saz_x_sax * cay;
    mat[7] = say * saz - caz_x_sax * cay;
    mat[8] = cax * cay;

    float tmp[12];
    tmp[0] = mat[0] * xx + mat[3] * yx + mat[6] * zx;
    tmp[1] = mat[1] * xx + mat[4] * yx + mat[7] * zx;
    tmp[2] = mat[2] * xx + mat[5] * yx + mat[8] * zx;
    tmp[3] = mat[0] * xy + mat[3] * yy + mat[6] * zy;
    tmp[4] = mat[1] * xy + mat[4] * yy + mat[7] * zy;
    tmp[5] = mat[2] * xy + mat[5] * yy + mat[8] * zy;
    tmp[6] = mat[0] * xz + mat[3] * yz + mat[6] * zz;
    tmp[7] = mat[1] * xz + mat[4] * yz + mat[7] * zz;
    tmp[8] = mat[2] * xz + mat[5] * yz + mat[8] * zz;
    tmp[9] = mat[0] * tx + mat[3] * ty + mat[6] * tz;
    tmp[10] = mat[1] * tx + mat[4] * ty + mat[7] * tz;
    tmp[11] = mat[2] * tx + mat[5] * ty + mat[8] * tz;

    xx = tmp[0];
    yx = tmp[1];
    zx = tmp[2];
    xy = tmp[3];
    yy = tmp[4];
    zy = tmp[5];
    xz = tmp[6];
    yz = tmp[7];
    zz = tmp[8];
    tx = tmp[9];
    ty = tmp[10];
    tz = tmp[11];
}

void CMatrix::Reorthogonalise()
{
    CVector up, right, forward;
    up.x = yx * zy - zx * yy;
    up.y = zx * xy - xx * zy;
    up.z = xx * yy - yx * xy;
    up *= CMaths::RecipSqrt(up.MagnitudeSqr());
    xz = up.x;
    yz = up.y;
    zz = up.z;
    right.x = yy * up.z - zy * up.y;
    right.y = zy * up.x - xy * up.z;
    right.z = xy * up.y - yy * up.x;
    right *= CMaths::RecipSqrt(right.MagnitudeSqr());
    xx = right.x;
    yx = right.y;
    zx = right.z;
    xy = up.y * right.z - up.z * right.y;
    yy = up.z * right.x - up.x * right.z;
    zy = up.x * right.y - up.y * right.x;
}

void CMatrix::ForceUpVector(CVector NewUp)
{
    GetUp() = NewUp;
    CVector right;
    right.x = yy * NewUp.z - zy * NewUp.y;
    right.y = zy * NewUp.x - xy * NewUp.z;
    right.z = xy * NewUp.y - yy * NewUp.x;
    xx = right.x;
    yx = right.y;
    zx = right.z;
    xy = NewUp.y * right.z - NewUp.z * right.y;
    yy = NewUp.z * right.x - NewUp.x * right.z;
    zy = NewUp.x * right.y - NewUp.y * right.x;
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
    CVector up = CrossProduct(*(CVector *)&Matrix.xx, Matrix.GetForward());
    float ux = up.x, uy = up.y, uz = up.z;
    // FAKEMATCH: the original kept these loads ahead of Reorthogonalise's (as volatile loads would), and an empty
    // memory barrier here reproduces that exactly. It emits no code; what the original had here is unknown.
    __asm__ volatile("" ::: "memory");
    Matrix.xz = ux;
    Matrix.yz = uy;
    Matrix.zz = uz;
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
