#pragma once

#include <stddef.h>

#include "RQTexture.h"

class RQRenderTarget;
class RQTexture;

enum RQTargetColorType
{
    TCT_RGB_565,
    TCT_RGBA_8888,
};

enum RQTargetDepthType
{
    TDT_None,
    TDT_LowAcc,
    TDT_HighAcc,
};

class RQRenderTarget
{
protected:
    RQTexture *targetTexture;
    RQTargetColorType colorType;
    RQTargetDepthType depthType;
    RQRenderTarget *sharedDepth;
    static RQRenderTarget *selected;
    RQRenderTarget(RQTargetColorType c, RQTargetDepthType d)
        : colorType(c),
          depthType(d),
          sharedDepth(NULL)
    {
    }
public:
    unsigned int GetWidth() const;
    unsigned int GetHeight() const;
    RQTextureFormat GetTextureFormat() const;
    RQTexture *GetTexture() { return targetTexture; }
    bool HasDepth() const;
    RQTargetColorType GetColorType() const { return colorType; }
    RQTargetDepthType GetDepthType() const { return depthType; }
    RQRenderTarget *GetSharedDepth() const;
    static RQRenderTarget *GetSelectedTarget();
    static RQRenderTarget *Create(unsigned int width, unsigned int height, RQTargetColorType colorType,
                                  RQTargetDepthType depthType);
    static RQRenderTarget *Create(unsigned int width, unsigned int height, RQTargetColorType colorType,
                                  RQRenderTarget *sharedDepth);
    static void Select(RQRenderTarget *toSelect, bool force);
    static void Viewport(int x, int y, unsigned int width, unsigned int height);
    static void Clear(unsigned int flags, float *color, float depth, int stencil);
    static void Delete(RQRenderTarget *toDelete);
};
