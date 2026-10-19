#pragma once

#include "../Core/Endianness.h"
#include "../Maths/Quaternion.h"
#include "../Maths/Vector.h"

class CVector;
struct CompressedQuat;

typedef int16 CompressedFloat;

typedef int8 CompressedFloat8;

struct CompressedVector
{
    CompressedFloat x;
    CompressedFloat y;
    CompressedFloat z;
};

struct CompressedQuat
{
    CompressedFloat x;
    CompressedFloat y;
    CompressedFloat z;
    CompressedFloat w;
};

CompressedFloat CompressNormalFloat(const float f);

float DecompressNormalFloat(const CompressedFloat i);

void CompressQuaternion(CompressedQuat &cq, const QuaternionData &q);

void DecompressQuaternion(QuaternionData &q, const CompressedQuat &cq);

CompressedFloat8 CompressTranslationFloat8(const float f);

float DecompressTranslationFloat8(const CompressedFloat8 i);

typedef class CVector CollisionVector;

typedef float CollisionFloat;

void CompressTranslationVector(CollisionVector &cv, const CVector &v);

void DecompressTranslationVector(CVector &v, const CollisionVector &cv);
