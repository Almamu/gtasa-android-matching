// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../RWMBR/SDK/src/batextur.h"
#include "../Maths/Rect.h"
#include "color.h"

class CSprite2d
{
public:
    RwTexture *mpTexture;

    CSprite2d();
    ~CSprite2d();
    void Delete();
    void SetTexture(char *pszName);
    void SetTexture(char *pszName, char *pszMaskName);
    void Draw(const CRect &Rectangle, const CRGBA &rgba);
    void Draw(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, const CRGBA &rgba);
    void DrawRotated(CRect &rect, float fRadians, const CRGBA &rgba);
    void Draw(const CRect &Rectangle, const CRGBA &rgba, float u1, float v1, float u2, float v2, float u3, float v3,
              float u4, float v4);
    static void InitPerFrame();
    static void DrawRect(const CRect &Rectangle, const CRGBA &rgba);
    static void DrawRect(const CRect &Rectangle, const CRGBA &topleftrgba, const CRGBA &toprightrgba,
                         const CRGBA &bottomleftrgba, const CRGBA &bottomrightrgba);
    static void DrawRectXLU(const CRect &Rectangle, const CRGBA &topleftrgba, const CRGBA &toprightrgba,
                            const CRGBA &bottomleftrgba, const CRGBA &bottomrightrgba);
    static void DrawBarChart(float x, float y, uint16 w, uint8 h, float value, int8 increase, bool8 legend,
                             bool8 border, CRGBA c, CRGBA c2);
    static void DrawCircleAtNearClip(const CVector2D &CenterOfCircle, float Radius, const CRGBA &rgba,
                                     int NumOfSectionsToCircle);
};
