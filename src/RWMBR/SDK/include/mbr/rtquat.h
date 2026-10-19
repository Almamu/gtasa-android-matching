#pragma once

#include "../../os/mbr/ostypes.h"
#include "../../src/plcore/batypes.h"

typedef struct RtQuat RtQuat;

struct RtQuat
{
    RwV3d imag;
    RwReal real;
};

#include "../../src/plcore/bamatrix.h"

// RenderWare's (macros, not in the DWARF); the bodies are RenderWare 3.7's, which the code matches term by term
#define RtQuatModulusSquaredMacro(q) ((q)->real * (q)->real + RwV3dDotProduct(&(q)->imag, &(q)->imag))

#define RtQuatConvertToMatrixMacro(qpQuat, mpMatrix) \
    { \
        RwReal rS; \
        RwV3d rV; \
        RwV3d square; \
        RwV3d cross; \
        RwV3d rW; \
        \
        rS = ((RwReal)2) / RtQuatModulusSquaredMacro((qpQuat)); \
        \
        RwV3dScale(&rV, &(qpQuat)->imag, rS); \
        RwV3dScale(&rW, &rV, (qpQuat)->real); \
        \
        square.x = (qpQuat)->imag.x * rV.x; \
        square.y = (qpQuat)->imag.y * rV.y; \
        square.z = (qpQuat)->imag.z * rV.z; \
        \
        cross.x = (qpQuat)->imag.y * rV.z; \
        cross.y = (qpQuat)->imag.z * rV.x; \
        cross.z = (qpQuat)->imag.x * rV.y; \
        \
        (mpMatrix)->right.x = ((RwReal)1) - (square.y + square.z); \
        (mpMatrix)->right.y = cross.z + rW.z; \
        (mpMatrix)->right.z = cross.y - rW.y; \
        \
        (mpMatrix)->up.x = cross.z - rW.z; \
        (mpMatrix)->up.y = ((RwReal)1) - (square.z + square.x); \
        (mpMatrix)->up.z = cross.x + rW.x; \
        \
        (mpMatrix)->at.x = cross.y + rW.y; \
        (mpMatrix)->at.y = cross.x - rW.x; \
        (mpMatrix)->at.z = ((RwReal)1) - (square.x + square.y); \
        \
        (mpMatrix)->pos.x = ((RwReal)0); \
        (mpMatrix)->pos.y = ((RwReal)0); \
        (mpMatrix)->pos.z = ((RwReal)0); \
        \
        rwMatrixSetFlags((mpMatrix), (rwMATRIXTYPEORTHOGONAL & ~rwMATRIXINTERNALIDENTITY)); \
    }

#define RtQuatConvertToMatrix(qpQuat, mpMatrix) RtQuatConvertToMatrixMacro(qpQuat, mpMatrix)

RwBool RtQuatConvertFromMatrix(RtQuat *const qpQuat, const RwMatrix *const mpMatrix);
RtQuat *RtQuatRotate(RtQuat *quat, const RwV3d *axis, RwReal angle, RwOpCombineType combineOp);
RwV3d *RtQuatTransformVectors(RwV3d *vectorsOut, const RwV3d *vectorsIn, const RwInt32 numPoints, const RtQuat *quat);

#define RtQuatReciprocalMacro(result, src) \
    { \
        RwReal val = RtQuatModulusSquaredMacro(src); \
        \
        if (val > (RwReal)0) \
        { \
            val = ((RwReal)1) / val; \
            (result)->real = (src)->real * val; \
            val = -val; \
            RwV3dScale(&(result)->imag, &(src)->imag, val); \
        } \
    }

#define RtQuatReciprocal(result, src) RtQuatReciprocalMacro(result, src)
