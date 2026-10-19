// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Object.h"

#include "../../RWMBR/SDK/src/baframe.h"

class CCutsceneObject : public CObject
{
    union
    {
        int32 m_boneIndex;
        RwFrame *m_pFrame;
    };
    CCutsceneObject *m_pObj;
    CVector m_vecInitialPos;
    CVector m_vecAddPos;
};
