// wip: 28 of 29 functions match. OnInitialTouch is 188 bytes where the original's is 172: here clang folds the
// 1/-1 choice after the advanced-selection test into a select (ite), while the original keeps a -1 block that the
// failed IsInside tests fall into and branches out to small 0 and 1 blocks that join the single store. Tried:
// presetting -1, a ternary, early returns, do/while with breaks, a local, inverted and == true/false tests
// (174-188 bytes, none at 172). Update's identical-looking chain matches.
#include "WidgetRegionTouchLayoutSelection.h"
#include "HID.h"
#include "TouchInterface.h"
#include "../Renderer/font.h"
#include "../Text/text.h"
#include "../skeleton/skeleton.h"
#include "../../OSWrapper/OS_BASE/OS/OSTime.h"

CWidgetRegionTouchLayoutSelection::CWidgetRegionTouchLayoutSelection(const char *pszSprite,
                                                                     const WidgetPosition &WidgetPos)
    : CWidgetRegion(pszSprite, WidgetPos, 0, HID_MAPPING_UNKNOWN)
{
    m_fFadeRate = 1024.0f;

    SetTexture(mSpriteOverlay, (char *)"white", true);

    m_nCurrentSelection = m_nInitialSelection = -1;

    SetTexture(mSpriteAttack, (char *)"punch", true);
    SetTexture(mSpriteCrouch, (char *)"hud_crouch", true);
    SetTexture(mSpriteSprint, (char *)"sprint", true);
    SetTexture(mSpriteSprintRim, (char *)"hud_circle", true);

    SetTexture(mSpriteRunningMan, (char *)"sprint", true);
    SetTexture(mSpriteRunningManBack, (char *)"CornerGradient", true);

    BuildRects();
}

void CWidgetRegionTouchLayoutSelection::BuildRects()
{
    mTitle = CRect(m_RectScreen.left, m_RectScreen.bottom + m_RectScreen.Height() * 0.0f, m_RectScreen.right,
                   m_RectScreen.bottom + m_RectScreen.Height() * 0.15f);
    mClassicSelection = CRect(m_RectScreen.left, m_RectScreen.bottom + m_RectScreen.Height() * 0.15f,
                              m_RectScreen.right, m_RectScreen.bottom + m_RectScreen.Height() * 0.5625f);
    mAdvancedSelection = CRect(m_RectScreen.left, m_RectScreen.bottom + m_RectScreen.Height() * 0.5625f,
                               m_RectScreen.right, m_RectScreen.bottom + m_RectScreen.Height());
}

void CWidgetRegionTouchLayoutSelection::Draw()
{
    if (m_Color.alpha)
    {
        float fAlpha = m_Color.alpha / 255.0f;

        CSprite2d::DrawRectXLU(mTitle, CRGBA(0, 0, 0, fAlpha * 150.0f), CRGBA(0, 0, 0, fAlpha * 150.0f),
                               CRGBA(0, 0, 0, fAlpha * 255.0f), CRGBA(0, 0, 0, fAlpha * 255.0f));
        CSprite2d::DrawRectXLU(mClassicSelection, CRGBA(0, 0, 0, fAlpha * 150.0f), CRGBA(0, 0, 0, fAlpha * 150.0f),
                               CRGBA(0, 0, 0, fAlpha * 255.0f), CRGBA(0, 0, 0, fAlpha * 255.0f));
        CSprite2d::DrawRectXLU(mAdvancedSelection, CRGBA(0, 0, 0, fAlpha * 150.0f), CRGBA(0, 0, 0, fAlpha * 150.0f),
                               CRGBA(0, 0, 0, fAlpha * 255.0f), CRGBA(0, 0, 0, fAlpha * 255.0f));

        CFont::SetBackground(false, false);
        CFont::SetWrapx(RsGlobal.screenWidth);
        CFont::SetCentreSize(RsGlobal.screenWidth / 640.0f * 640.0f);
        CFont::SetProportional(true);
        CFont::SetColor(CRGBA(255, 255, 255, fAlpha * 255.0f));
        CFont::SetDropColor(CRGBA(0, 0, 0, fAlpha * 255.0f));
        CFont::SetEdge(1);
        CFont::SetFontStyle(3);

        float fTextScale = mTitle.Height() * 0.02125f;
        CFont::SetScale(fTextScale);

        float fWidthLimit = m_RectScreen.Width() * 0.66f;

        float fWidth = CFont::GetStringWidth(TheText.Get("TOU_HEA"), true, false);

        if (fWidth > fWidthLimit)
        {
            fTextScale *= fWidthLimit / fWidth;
            CFont::SetScale(fTextScale);
        }

        fWidth = CFont::GetStringWidth(TheText.Get("TOU_C"), true, false);

        if (fWidth > fWidthLimit)
        {
            fTextScale *= fWidthLimit / fWidth;
            CFont::SetScale(fTextScale);
        }

        fWidth = CFont::GetStringWidth(TheText.Get("TOU_A"), true, false);

        if (fWidth > fWidthLimit)
        {
            fTextScale *= fWidthLimit / fWidth;
            CFont::SetScale(fTextScale);
        }

        CFont::SetOrientation(0);
        CFont::PrintString(mTitle.GetCenter().x, mTitle.GetCenter().y - CFont::GetHeight(false) * 0.5f,
                           TheText.Get("TOU_HEA"));
        CFont::RenderFontBuffer();

        CFont::SetOrientation(1);

        CFont::PrintString(mClassicSelection.left + mClassicSelection.Width() * 0.05f,
                           mClassicSelection.bottom + mClassicSelection.Height() * 0.1f, TheText.Get("TOU_C"));
        CFont::RenderFontBuffer();

        CFont::PrintString(mAdvancedSelection.left + mAdvancedSelection.Width() * 0.05f,
                           mAdvancedSelection.bottom + mAdvancedSelection.Height() * 0.1f, TheText.Get("TOU_A"));
        CFont::RenderFontBuffer();

        CFont::SetFontStyle(1);

        fTextScale = mTitle.Height() * 0.019f;
        CFont::SetScale(fTextScale);

        fWidthLimit = m_RectScreen.Width() * 0.625f * 3.0f;

        fWidth = CFont::GetStringWidth(TheText.Get("TOU_CLA"), true, false);

        if (fWidth > fWidthLimit)
        {
            fTextScale *= fWidthLimit / fWidth;
            CFont::SetScale(fTextScale);
        }

        fWidth = CFont::GetStringWidth(TheText.Get("TOU_ADV"), true, false);

        if (fWidth > fWidthLimit)
        {
            fTextScale *= fWidthLimit / fWidth;
            CFont::SetScale(fTextScale);
        }

        CFont::SetWrapx(m_RectScreen.left + m_RectScreen.Width() * 0.675f);

        CFont::PrintString(mClassicSelection.left + mClassicSelection.Width() * 0.05f,
                           mClassicSelection.bottom + mClassicSelection.Height() * 0.35f, TheText.Get("TOU_CLA"));
        CFont::RenderFontBuffer();

        CFont::PrintString(mAdvancedSelection.left + mAdvancedSelection.Width() * 0.05f,
                           mAdvancedSelection.bottom + mAdvancedSelection.Height() * 0.35f, TheText.Get("TOU_ADV"));
        CFont::RenderFontBuffer();

        DrawClassicButtons();
        DrawAdaptedButtons();

        switch (m_nCurrentSelection)
        {
        case 0:
            mSpriteOverlay.Draw(mClassicSelection, CRGBA(255, 255, 255, fAlpha * 75.0f));
            break;
        case 1:
            mSpriteOverlay.Draw(mAdvancedSelection, CRGBA(255, 255, 255, fAlpha * 75.0f));
            break;
        }
    }
}

void CWidgetRegionTouchLayoutSelection::DrawClassicButtons()
{
    float fAlpha = m_Color.alpha / 255.0f;

    float fButtonScale = mClassicSelection.Height() * 0.2125f;
    float fPadding = mClassicSelection.Height() * 0.04f;

    CRect RectCrouch(mClassicSelection.right - fPadding - fButtonScale * 2.0f,
                     mClassicSelection.bottom + mClassicSelection.Height() * 0.275f - fButtonScale,
                     mClassicSelection.right - fPadding,
                     mClassicSelection.bottom + mClassicSelection.Height() * 0.275f + fButtonScale);

    mSpriteCrouch.Draw(RectCrouch, CRGBA(255, 255, 255, fAlpha * 255.0f));
    mSpriteCrouch.Draw(RectCrouch, CRGBA(255, 255, 255, fAlpha * 255.0f));

    CRect RectAttack(mClassicSelection.right - fPadding * 2.0f - fButtonScale * 4.0f,
                     mClassicSelection.bottom + mClassicSelection.Height() * 0.275f - fButtonScale,
                     mClassicSelection.right - fPadding * 2.0f - fButtonScale * 2.0f,
                     mClassicSelection.bottom + mClassicSelection.Height() * 0.275f + fButtonScale);

    mSpriteAttack.Draw(RectAttack, CRGBA(255, 255, 255, fAlpha * 255.0f));
    mSpriteAttack.Draw(RectAttack, CRGBA(255, 255, 255, fAlpha * 255.0f));

    CRect RectSprint(mClassicSelection.right - fPadding - fButtonScale * 2.0f,
                     mClassicSelection.bottom + mClassicSelection.Height() * 0.75f - fButtonScale,
                     mClassicSelection.right - fPadding,
                     mClassicSelection.bottom + mClassicSelection.Height() * 0.75f + fButtonScale);

    mSpriteSprintRim.Draw(RectSprint, CRGBA(255, 255, 255, fAlpha * 255.0f));
    mSpriteSprintRim.Draw(RectSprint, CRGBA(255, 255, 255, fAlpha * 255.0f));

    mSpriteSprint.Draw(RectSprint, CRGBA(255, 255, 255, fAlpha * 255.0f));
    mSpriteSprint.Draw(RectSprint, CRGBA(255, 255, 255, fAlpha * 255.0f));
}

void CWidgetRegionTouchLayoutSelection::DrawAdaptedButtons()
{
    float fAlpha = m_Color.alpha / 255.0f;

    float fButtonScale = mAdvancedSelection.Height() * 0.2125f;
    float fPadding = mAdvancedSelection.Height() * 0.04f;

    CRect RectAttack(mAdvancedSelection.right - fPadding * 2.0f - fButtonScale * 4.0f,
                     mAdvancedSelection.bottom + mAdvancedSelection.Height() * 0.275f - fButtonScale,
                     mAdvancedSelection.right - fPadding * 2.0f - fButtonScale * 2.0f,
                     mAdvancedSelection.bottom + mAdvancedSelection.Height() * 0.275f + fButtonScale);

    mSpriteAttack.Draw(RectAttack, CRGBA(255, 255, 255, fAlpha * 255.0f));
    mSpriteAttack.Draw(RectAttack, CRGBA(255, 255, 255, fAlpha * 255.0f));

    fButtonScale *= 1.5f;

    CRect RectRunningMan(mAdvancedSelection.right - fPadding - fButtonScale * 2.0f,
                         mAdvancedSelection.bottom + mAdvancedSelection.Height() * 0.75f - fButtonScale,
                         mAdvancedSelection.right - fPadding,
                         mAdvancedSelection.bottom + mAdvancedSelection.Height() * 0.75f + fButtonScale);

    mSpriteRunningMan.Draw(RectRunningMan, CRGBA(255, 255, 255, fAlpha * 255.0f));
    mSpriteRunningMan.Draw(RectRunningMan, CRGBA(255, 255, 255, fAlpha * 255.0f));

    CRect RectRunningManBack(mAdvancedSelection.right - mAdvancedSelection.Height() * 0.75f,
                             mAdvancedSelection.top - mAdvancedSelection.Height() * 0.75f,
                             mAdvancedSelection.right,
                             mAdvancedSelection.top);

    mSpriteRunningManBack.Draw(RectRunningManBack, CRGBA(255, 255, 255, fAlpha * 100.0f));
}

void CWidgetRegionTouchLayoutSelection::OnInitialTouch()
{
    if (mClassicSelection.IsInside(CTouchInterface::GetTouchPosition(m_nTouchIndex)))
        m_nInitialSelection = 0;
    else if (mAdvancedSelection.IsInside(CTouchInterface::GetTouchPosition(m_nTouchIndex)))
        m_nInitialSelection = 1;
    else
        m_nInitialSelection = -1;
}

void CWidgetRegionTouchLayoutSelection::Update()
{
    BuildRects();

    ManageAlpha();

    CWidgetRegion::Update();

    if (!m_bEnabled)
        return;

    if (this == m_pInitialTouchWidget[m_nTouchIndex])
    {
        if (IsTouched(NULL) == true)
        {
            if (m_nInitialSelection == 0 &&
                mClassicSelection.IsInside(CTouchInterface::GetTouchPosition(m_nTouchIndex)))
                m_nCurrentSelection = 0;
            else if (m_nInitialSelection == 1 &&
                     mAdvancedSelection.IsInside(CTouchInterface::GetTouchPosition(m_nTouchIndex)))
                m_nCurrentSelection = 1;
            else
                m_nCurrentSelection = -1;
        }
        else if (!IsReleased(NULL))
        {
            m_nCurrentSelection = -1;
        }
    }

    static float fLastAnalogtime;

    if (CHID::Implements(HID_MAPPING_MENU_UP) || CHID::Implements(HID_MAPPING_MENU_DOWN) ||
        CHID::Implements(HID_MAPPING_PED_MOVE_Y) == true)
    {
        if (CHID::Replaces(HID_MAPPING_MENU_UP) || CHID::Replaces(HID_MAPPING_MENU_DOWN) ||
            CHID::Replaces(HID_MAPPING_PED_MOVE_Y) == true)
            m_nCurrentSelection = CMaths::Max(m_nCurrentSelection, 0.0f);

        if (CHID::IsReleased(HID_MAPPING_MENU_UP) ||
            (OS_TimeAccurate() - fLastAnalogtime > 0.25 && CHID::IsPressedNegative(HID_MAPPING_PED_MOVE_Y) == true))
        {
            m_nCurrentSelection--;

            fLastAnalogtime = OS_TimeAccurate();

            if (m_nCurrentSelection < 0)
                m_nCurrentSelection = 1;
        }

        if (CHID::IsReleased(HID_MAPPING_MENU_DOWN) ||
            (OS_TimeAccurate() - fLastAnalogtime > 0.25 && CHID::IsPressedPositive(HID_MAPPING_PED_MOVE_Y) == true))
        {
            m_nCurrentSelection++;

            fLastAnalogtime = OS_TimeAccurate();

            if (m_nCurrentSelection >= 2)
                m_nCurrentSelection = 0;
        }
    }
}

bool CWidgetRegionTouchLayoutSelection::IsReleased(CVector2D *pVecOut)
{
    if (CWidget::IsReleased(pVecOut))
        return true;

    if (CHID::Implements(HID_MAPPING_ACCEPT) == true && CHID::IsReleased(HID_MAPPING_ACCEPT))
        return true;

    return false;
}
