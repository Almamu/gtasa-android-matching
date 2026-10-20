#include "PlayerSkin.h"
#include "../Core/Debug.h"
#include "../Core/Timer.h"
#include "../RwStuff/TxdStore.h"
#include "../RwStuff/lights.h"
#include "../RwStuff/setup.h"
#include "../../RWMBR/SDK/src/bacamera.h"
#include "../../RWMBR/SDK/src/baframe.h"
#include "../../RWMBR/SDK/world/baclump.h"
#include <stdio.h>
#include <string.h>

uint32 CPlayerSkin::m_txdSlot;

// never set on this platform: its loads fold to NULL
static RpClump *gpPlayerClump;

void CPlayerSkin::Initialise()
{
    m_txdSlot = CTxdStore::AddTxdSlot("skin", "player", false);
    CTxdStore::Create(m_txdSlot);
    CTxdStore::AddRef(m_txdSlot);
}

void CPlayerSkin::Shutdown()
{
    CTxdStore::RemoveTxdSlot(m_txdSlot);
}

RwTexture *CPlayerSkin::GetSkinTexture(const char *pName)
{
    RwTexture *pTexture;

    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(m_txdSlot, NULL);
    pTexture = RwTextureRead(pName, NULL);
    CTxdStore::PopCurrentTxd();

    if (pTexture)
        return pTexture;

    if (!strcmp(pName, "$$\"\"") || pName[0] == '\0')
        sprintf(gString, "models\\generic\\player.bmp", pName);
    else
        sprintf(gString, "skins\\%s.bmp", pName);

    return pTexture;
}

void CPlayerSkin::BeginFrontendSkinEdit()
{
}

void CPlayerSkin::EndFrontendSkinEdit()
{
}

void CPlayerSkin::RenderFrontendSkinEdit()
{
    static float rotation = 0.0f;
    static UInt32 LastFlash = 0;

    RwMatrix *pMatrix = RwFrameGetMatrix(RwCameraGetFrame(Scene.camera));

    RwV3d axis = {0.0f, 1.0f, 0.0f};

    RwV3d pos = {1.35f, 0.1f, 7.725f};
    RwFrame *frame = RpClumpGetFrame(gpPlayerClump);
    RwRGBAReal AmbientColour = {0.65f, 0.65f, 0.65f, 1.0f};

    if (CTimer::m_snTimeInMillisecondsPauseMode - LastFlash >= 8)
    {
        rotation += 2.0f;
        if (rotation > 360.0f)
            rotation -= 360.0f;

        LastFlash = CTimer::m_snTimeInMillisecondsPauseMode;
    }

    RwFrameTransform(frame, pMatrix, rwCOMBINEREPLACE);
    RwFrameTranslate(frame, &pos, rwCOMBINEPRECONCAT);
    RwFrameRotate(frame, &axis, rotation, rwCOMBINEPRECONCAT);
    RwFrameUpdateObjects(frame);

    SetAmbientColours(&AmbientColour);

    RpClumpRender(gpPlayerClump);
}
