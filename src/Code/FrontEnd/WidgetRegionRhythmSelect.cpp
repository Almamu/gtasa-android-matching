#include "WidgetRegionRhythmSelect.h"
#include "../Audio/AudioEngine.h"
#include "../Audio/IOPAudioRPC.h"
#include "../Control/script.h"
#include "../../OSWrapper/OS_BASE/LIB/LIBInput.h"
#include <math.h>
#include <string.h>

static int nBeatTime = -1;
static bool bScore;

CWidgetRegionRhythmSelect::CWidgetRegionRhythmSelect(const char *pszSprite, const WidgetPosition &Position)
    : CWidgetButton(pszSprite, Position, 0, WIDGET_FLAG_ENABLED_IN_CUTSCENE, HID_MAPPING_UNKNOWN)
{
    m_Sprite.SetTexture((char *)"cring");
    mSpriteNext.SetTexture((char *)"up");
    mSpriteCurrent.SetTexture((char *)"up");
    mSpritePrev.SetTexture((char *)"up");

    nCurrDir = -1;
    fRadians = fCurRadians = 3.1415927f;

    bRhythm = false;
    SpriteNextColor = CRGBA(255, 255, 255, 255);
    SpritePrevColor = CRGBA(255, 255, 255, 255);

    nSpritePrevAlpha = 0;
}

void CWidgetRegionRhythmSelect::Update()
{
    CWidgetButton::Update();

    Int32 ActualIndex = 10;
    tBeatInfo *pBeatInfo;

    int nBeatType;
    int nBeatNumber;
    bool bFoundBeatInfo;

    pBeatInfo = AudioEngine.GetBeatInfo();

    if (pBeatInfo->bBeatInfoPresent)
    {
        nBeatTime = pBeatInfo->BeatWindow[ActualIndex].Time;
        nBeatType = pBeatInfo->BeatWindow[ActualIndex].Type;
        bFoundBeatInfo = true;
        nBeatNumber = pBeatInfo->BeatNumber;
    }
    else
    {
        bFoundBeatInfo = false;
        nBeatType = -1;
        nBeatNumber = -1;
    }

    bRhythm = false;

    if (nBeatTime < 3500 && CTheScripts::pActiveScripts &&
        (!strcmp(CTheScripts::pActiveScripts->ScriptName, "lowgame") ||
         !strcmp(CTheScripts::pActiveScripts->ScriptName, "bdisply")))
        bRhythm = true;
    else if (nBeatType != -1 && nBeatTime > 0 && nBeatTime < 3500)
        bRhythm = true;
    else
        return;

    static int nLastBeatNumber;

    if (bFoundBeatInfo == true)
    {
        if (nLastBeatNumber != nBeatNumber)
        {
            bScore = false;
            nPrevDir = -1;
            nLastBeatNumber = nBeatNumber;
        }

        SpriteNextColor = CRGBA(255, 255, 255, 255);

        if (bScore == true)
        {
            switch (nPrevDir)
            {
            case 2:
                SpriteNextColor = CRGBA(0, 255, 0, 255);
                SpritePrevColor = CRGBA(0, 255, 0, 255);
                nSpritePrevAlpha = 255;
                break;
            case 3:
                SpriteNextColor = CRGBA(255, 165, 0, 255);
                SpritePrevColor = CRGBA(255, 165, 0, 255);
                nSpritePrevAlpha = 255;
                break;
            case 0:
                SpriteNextColor = CRGBA(255, 255, 0, 255);
                SpritePrevColor = CRGBA(255, 255, 0, 255);
                nSpritePrevAlpha = 255;
                break;
            case 1:
                SpriteNextColor = CRGBA(0, 0, 255, 255);
                SpritePrevColor = CRGBA(0, 0, 255, 255);
                nSpritePrevAlpha = 255;
                break;
            default:
                break;
            }
        }

        switch (nBeatType)
        {
        case 2:
        case 9:
            mSpriteNext.SetTexture((char *)"left");

            if (nBeatTime > 0 && nBeatTime < 5000 && nCurrDir == 2)
            {
                mSpritePrev.SetTexture((char *)"left");
                nPrevDir = nCurrDir;
                SpriteNextColor = CRGBA(0, 255, 0, 255);
                SpritePrevColor = CRGBA(0, 255, 0, 255);
                nSpritePrevAlpha = 255;
                bScore = true;
            }
            break;
        case 4:
        case 10:
            mSpriteNext.SetTexture((char *)"right");

            if (nBeatTime > 0 && nBeatTime < 5000 && nCurrDir == 3)
            {
                mSpritePrev.SetTexture((char *)"right");
                nPrevDir = nCurrDir;
                SpriteNextColor = CRGBA(255, 165, 0, 255);
                SpritePrevColor = CRGBA(255, 165, 0, 255);
                nSpritePrevAlpha = 255;
                bScore = true;
            }
            break;
        case 3:
        case 13:
            mSpriteNext.SetTexture((char *)"up");

            if (nBeatTime > 0 && nBeatTime < 5000 && nCurrDir == 0)
            {
                mSpritePrev.SetTexture((char *)"up");
                nPrevDir = nCurrDir;
                SpriteNextColor = CRGBA(255, 255, 0, 255);
                SpritePrevColor = CRGBA(255, 255, 0, 255);
                nSpritePrevAlpha = 255;
                bScore = true;
            }
            break;
        case 1:
        case 14:
            mSpriteNext.SetTexture((char *)"down");

            if (nBeatTime > 0 && nBeatTime < 5000 && nCurrDir == 1)
            {
                mSpritePrev.SetTexture((char *)"down");
                nPrevDir = nCurrDir;
                SpriteNextColor = CRGBA(0, 0, 255, 255);
                SpritePrevColor = CRGBA(0, 0, 255, 255);
                nSpritePrevAlpha = 255;
                bScore = true;
            }
            break;
        }

        if (nSpritePrevAlpha)
        {
            if (pBeatInfo->BeatWindow[ActualIndex - 1].Time <= 0)
            {
                nSpritePrevAlpha -= 10;
                if (nSpritePrevAlpha < 0)
                    nSpritePrevAlpha = 0;
            }
            else
                nSpritePrevAlpha = 0;
        }

        SpritePrevColor.alpha = nSpritePrevAlpha;
    }

    static bool bAnchorSet;

    int x = 0, y = 0;
    CVector2D vDir;

    if (LIB_PointerGetButton(0, 0) == OSPS_ButtonDown)
    {
        LIB_PointerGetCoordinates(0, &x, &y, NULL);
        vCurrPoint.x = x;
        vCurrPoint.y = y;

        if (bAnchorSet != true)
        {
            vCurrAnchor = vCurrPoint;
            bAnchorSet = true;
        }

        if (fabs(vCurrPoint.x - vCurrAnchor.x) > 22.0f || fabs(vCurrPoint.y - vCurrAnchor.y) > 22.0f)
        {
            vDir = vCurrPoint - vCurrAnchor;
            vCurrAnchor = vCurrPoint;

            fRadians = atan2f(-vDir.x, vDir.y);
        }
    }
    else
    {
        bAnchorSet = false;
        nCurrDir = -1;
    }

    if (fRadians >= 1.3f && fRadians <= 1.9f)
        nCurrDir = 2;
    else if (fRadians <= -1.3f && fRadians >= -1.9f)
        nCurrDir = 3;
    else if (fRadians >= -0.3f && fRadians <= 0.3f)
        nCurrDir = 1;
    else if (fRadians >= 2.9 || fRadians < -3.0f)
        nCurrDir = 0;
    else
        nCurrDir = -1;

    if (LIB_PointerGetButton(0, 0) != OSPS_ButtonDown)
        nCurrDir = -1;
}

void CWidgetRegionRhythmSelect::Draw()
{
    if (bRhythm)
    {
        m_Color.alpha = 255;
        CWidgetButton::Draw();

        CRect r = GetScreenRect();
        r.left += GetScreenRect().Height() * 0.08f;
        r.bottom += GetScreenRect().Height() * 0.08f;
        r.right = r.left + GetScreenRect().Height() * 0.85f;
        r.top = r.bottom + GetScreenRect().Width() * 0.85f;

        mSpriteNext.Draw(r, SpriteNextColor);

        if (SpritePrevColor.alpha)
            mSpritePrev.Draw(r, SpritePrevColor);

        if (LIB_PointerGetButton(0, 0) == OSPS_ButtonDown)
            mSpriteCurrent.DrawRotated(r, fRadians, CRGBA(255, 255, 255, 128));
    }
}
