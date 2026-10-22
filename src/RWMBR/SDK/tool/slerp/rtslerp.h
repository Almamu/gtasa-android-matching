#pragma once

#include "../../os/mbr/ostypes.h"
#include "../../src/plcore/batypes.h"
#include "../../include/mbr/rtquat.h"
#include "../../src/plcore/bamatrix.h"

// RenderWare's (not in the DWARF)
enum RtSlerpType
{
    rtSLERPREFNONE = 0,
    rtSLERPREFSTARTMAT = 1,
    rtSLERPREFENDMAT = 2,
    rtSLERPREFALL = rtSLERPREFSTARTMAT | rtSLERPREFENDMAT
};

typedef struct RtSlerp RtSlerp;

struct RtSlerp
{
    RwInt32 matRefMask;
    RwMatrix *startMat;
    RwMatrix *endMat;
    RwV3d axis;
    RwReal angle;
    RwBool useLerp;
};

typedef struct RtQuatSlerpCache RtQuatSlerpCache;

struct RtQuatSlerpCache
{
    RtQuat raFrom;
    RtQuat raTo;
    RwReal omega;
    RwBool nearlyZeroOm;
};

typedef struct RtQuatSlerpArgandCache RtQuatSlerpArgandCache;

struct RtQuatSlerpArgandCache
{
    RtQuat logTo;
    RtQuat logBase;
};

RtSlerp *RtSlerpCreate(RwInt32 nMatRefMask);
RtSlerp *RtSlerpInitialize(RtSlerp *spSlerp, RwMatrix *mpMat1, RwMatrix *mpMat2);
void RtSlerpDestroy(RtSlerp *spSlerp);
RwMatrix *RtSlerpGetMatrix(RtSlerp *spSlerp, RwMatrix *mpResultMat, RwReal nDelta);
RtSlerp *RtSlerpSetLerp(RtSlerp *spSlerp, RwBool useLerp);
void RtQuatSetupSlerpCache(RtQuat *qpFrom, RtQuat *qpTo, RtQuatSlerpCache *sCache);
void RtQuatSetupSlerpArgandCache(RtQuat *qpFrom, RtQuat *qpTo, RtQuatSlerpArgandCache *sArgandCache);

// RenderWare's sine for -pi..pi (a macro, not in the DWARF; its locals z, v and r are): FreeBSD's __kernel_sin
// polynomial in float. Which header defines it is unconfirmed
#define rwSIN_S1 (-1.66666666666666324348e-01f)
#define rwSIN_S2 (8.33333333332248946124e-03f)
#define rwSIN_S3 (-1.98412698298579493134e-04f)
#define rwSIN_S4 (2.75573137070700676789e-06f)
#define rwSIN_S5 (-2.50507602534068634195e-08f)
#define rwSIN_S6 (1.58969099521155010221e-10f)

#define RwSinMinusPiToPiMacro(result, x) \
    { \
        const float z = (x) * (x); \
        const float v = z * (x); \
        const float r = (rwSIN_S2 + z * (rwSIN_S3 + z * (rwSIN_S4 + z * (rwSIN_S5 + z * rwSIN_S6)))); \
        (result) = (x) + v * (rwSIN_S1 + z * r); \
    }

#define RtQuatSlerpMacro(qpResult, qpFrom, qpTo, rT, sCache) \
    { \
        if ((rT) <= ((RwReal)0)) \
        { \
            *(qpResult) = *(qpFrom); \
        } \
        else if (((RwReal)1) <= (rT)) \
        { \
            *(qpResult) = *(qpTo); \
        } \
        else \
        { \
            RwReal rSclFrom = ((RwReal)1) - (rT); \
            RwReal rSclTo = (rT); \
\
            if (!((sCache)->nearlyZeroOm)) \
            { \
                rSclFrom *= (sCache)->omega; \
                RwSinMinusPiToPiMacro(rSclFrom, rSclFrom); \
                rSclTo *= (sCache)->omega; \
                RwSinMinusPiToPiMacro(rSclTo, rSclTo); \
            } \
\
            RwV3dScaleMacro(&(qpResult)->imag, &(sCache)->raFrom.imag, rSclFrom); \
            RwV3dIncrementScaledMacro(&(qpResult)->imag, &(sCache)->raTo.imag, rSclTo); \
            (qpResult)->real = ((sCache)->raFrom.real * rSclFrom) + ((sCache)->raTo.real * rSclTo); \
        } \
    }

#define RtQuatSlerp(qpResult, qpFrom, qpTo, rT, sCache) RtQuatSlerpMacro(qpResult, qpFrom, qpTo, rT, sCache)
