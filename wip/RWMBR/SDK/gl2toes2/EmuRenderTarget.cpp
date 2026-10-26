// Work in progress: all 23 functions match (tools/funcdiff.py), but the unit doesn't link identical. Left:
// - .rodata: emu_BindAltRenderTarget's clear colour {0, 0, 0, 1} (also inlined into emu_ResolveShadowTarget) went
//   into a mergeable .rodata.cst16 that ld merged with an identical constant of an earlier object (0x5e8518, inside
//   what tools/split.py gives barstate.o as a plain .rodata of 0x20 bytes); emu_BindShadowRenderTarget's {1, 1, 1, 1}
//   stayed at 0x5e8538, which the split gives this unit as a plain .rodata of 0x18 bytes. Built from source, both
//   constants land in our .rodata.cst16 and the output .rodata grows by 16 bytes. Needs the split to write both
//   pieces' constants as mergeable .rodata.cst16 (docs/source-layout.md, "Constant pools"); unconfirmed which
//   other objects share the merged class.
#include "stubbedgl.h"
#include "glinterface.h"
#include "emuinternal.h"
#include "../rq/RQRenderTarget.h"
#include "../rq/RQTexture.h"
#include "../rq/RQVector.h"
#include "../rq/RenderQueue.h"
#include "../../../OSWrapper/OS_BASE/OS/OSSystem.h"

#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_STENCIL_BUFFER_BIT 0x00000400
#define GL_COLOR_BUFFER_BIT 0x00004000

typedef double GLclampd;

// defined in rq/es2/RQES2ShaderBuilder.cpp
extern const char *contrastVShader;
extern const char *contrastPShader;
extern const char *gradingPShader;
extern const char *blurPShader;
extern const char *shadowResolvePShader;

// defined in driver/mbr/barstate.cpp
void ResetBlend();

bool NoRenderTarget;
bool UseWP8ForcedPortrait = true;
RQRenderTarget *backTarget;
RQRenderTarget *hackTarget;
RQRenderTarget *shadowTarget;
static GLvoid *contrastShader;
RQVector contrastMult(1.0f, 1.0f, 1.0f, 1.0f);
RQVector contrastAdd;
static GLvoid *gradingShader;
static GLvoid *blurShader;
static RQVector redGrade(1.0f, 0.0f, 0.0f, 0.0f);
static RQVector greenGrade(0.0f, 1.0f, 0.0f, 0.0f);
static RQVector blueGrade(0.0f, 0.0f, 1.0f, 0.0f);
bool usingGrading;
float gradeBlur;
static GLvoid *shadowResolveShader;
int renderWidth;
int renderHeight;
bool flushedSinceSwap;

void emu_glViewport(GLint x, GLint y, GLsizei width, GLsizei height)
{
    if (emu_IsAltRenderTarget())
    {
        if (flushedSinceSwap)
            return;
        x = x * renderWidth / OS_ScreenGetWidth();
        y = y * renderHeight / OS_ScreenGetHeight();
        width = width * renderWidth / OS_ScreenGetWidth();
        height = height * renderHeight / OS_ScreenGetHeight();
    }
    RQRenderTarget::Viewport(x, y, width, height);
}

static float curClearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
static float curClearDepth = 1.0f;
static int curClearStencil = 0;

void emu_glClear(GLbitfield mask)
{
    unsigned int flags = 0;
    if (mask & GL_COLOR_BUFFER_BIT)
        flags |= CC_Color;
    if (mask & GL_DEPTH_BUFFER_BIT)
        flags |= CC_Depth;
    if (mask & GL_STENCIL_BUFFER_BIT)
        flags |= CC_Stencil;
    if (flags)
        RQRenderTarget::Clear(flags, curClearColor, curClearDepth, curClearStencil);
}

void emu_glClearColor(GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha)
{
    curClearColor[0] = red;
    curClearColor[1] = green;
    curClearColor[2] = blue;
    curClearColor[3] = alpha;
}

void emu_glClearDepth(GLclampd depth)
{
    curClearDepth = depth;
}

void emu_glClearStencil(GLint s)
{
    curClearStencil = s;
}

void emu_glScissor(GLint x, GLint y, GLsizei width, GLsizei height)
{
}

int emu_IsAltRenderTarget()
{
    return !NoRenderTarget && backTarget != NULL;
}

GLboolean emu_IsAltDrawing()
{
    return emu_IsAltRenderTarget() && !flushedSinceSwap;
}

void emu_SetAltRenderTarget(GLsizei width, GLsizei height)
{
    if (renderWidth == width && renderHeight == height)
        return;

    if (backTarget)
    {
        RQRenderTarget::Delete(backTarget);
        if (width == 0 || height == 0)
        {
            if (shadowTarget)
            {
                RQRenderTarget::Delete(shadowTarget);
                shadowTarget = NULL;
            }
            backTarget = NULL;
            renderWidth = 0;
            renderHeight = 0;
            return;
        }
        if (shadowTarget)
        {
            RQRenderTarget::Delete(shadowTarget);
            shadowTarget = NULL;
        }
    }
    else
    {
        if (!contrastShader)
        {
            contrastShader = emu_CustomShaderCreate(contrastPShader, contrastVShader);
            gradingShader = emu_CustomShaderCreate(gradingPShader, contrastVShader);
            blurShader = emu_CustomShaderCreate(blurPShader, contrastVShader);
            shadowResolveShader = emu_CustomShaderCreate(shadowResolvePShader, contrastVShader);
        }
        if (RQHasCap(RQC_IsAdreno320))
            hackTarget = RQRenderTarget::Create(32, 32, TCT_RGBA_8888, TDT_None);
    }

    if (NoRenderTarget)
        return;

    renderWidth = width;
    renderHeight = height;
    backTarget = RQRenderTarget::Create(width, height, TCT_RGB_565, TDT_HighAcc);
    RQRenderTarget::Select(backTarget, true);
    float clearColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    RQRenderTarget::Clear(CC_Color, clearColor, 0.0f, 0);
}

void emu_ClearAltRenderTarget(float r, float g, float b)
{
    RQRenderTarget::Select(backTarget, true);
    float clearColor[4] = {r, g, b, 1.0f};
    RQRenderTarget::Clear(CC_Color, clearColor, 0.0f, 0);
}

void SetTargetCoords(bool UseWP8Orientation)
{
    emu_glVertex3f(-1.0f, 1.0f, gradeBlur);
    emu_glTexCoord2f(0.0f, 1.0f);
    emu_glVertex3f(1.0f, 1.0f, gradeBlur);
    emu_glTexCoord2f(1.0f, 1.0f);
    emu_glVertex3f(-1.0f, -1.0f, gradeBlur);
    emu_glTexCoord2f(0.0f, 0.0f);
    emu_glVertex3f(1.0f, -1.0f, gradeBlur);
    emu_glTexCoord2f(1.0f, 0.0f);
}

void emu_SetAltTargetTexture()
{
    backTarget->GetTexture()->Select(0);
}

void emu_SetShadowTargetTexture()
{
    shadowTarget->GetTexture()->Select(0);
}

void emu_BindAltRenderTarget();

void emu_ResolveShadowTarget(float alpha)
{
    emu_BindAltRenderTarget();
    if (NoRenderTarget)
        return;

    bool wasDepthEnabled = (curEmulatorStateFlags & 0x1000000) != 0;
    GLboolean wasBlendEnabled = emu_InternalGetBlend();

    float alphaColor[4] = {alpha, alpha, alpha, alpha};

    emu_CustomShaderSet(shadowResolveShader);
    emu_CustomShaderUniform(shadowResolveShader, 0x14, 4, alphaColor);

    renderQueue->QueueCommand(rqEnableDepthRead);
    {
        const int send = 0;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    emu_InternalEnableBlend();
    renderQueue->QueueCommand(rqBlendFunc);
    {
        const int send = 4;
        renderQueue->QueueData(&send, sizeof(send));
    }
    {
        const int send = 5;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    renderQueue->QueueCommand(rqSetCull);
    {
        const unsigned int send = 0;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();

    RQTexture *selected = RQTexture::GetSelected(0);
    shadowTarget->GetTexture()->Select(0);

    emu_glBegin(GL_TRIANGLE_STRIP);
    SetTargetCoords(false);
    emu_glEnd();

    emu_CustomShaderSet(NULL);

    if (wasDepthEnabled)
    {
        renderQueue->QueueCommand(rqEnableDepthRead);
        {
            const int send = 1;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
    }

    ResetBlend();
    if (wasBlendEnabled)
        emu_InternalEnableBlend();
    else
        emu_InternalDisableBlend();

    if (selected)
        selected->Select(0);
}

void emu_FlushAltRenderTarget()
{
    if (flushedSinceSwap || !backTarget)
        return;

    RQRenderTarget::Select(NULL, true);

    bool wasDepthEnabled = (curEmulatorStateFlags & 0x1000000) != 0;
    GLboolean wasBlendEnabled = emu_InternalGetBlend();

    if (usingGrading)
    {
        GLvoid *curShader = gradeBlur != 0.0f ? blurShader : gradingShader;
        emu_CustomShaderSet(curShader);
        emu_CustomShaderUniform(curShader, 0x14, 4, redGrade.arr);
        emu_CustomShaderUniform(curShader, 0x15, 4, greenGrade.arr);
        emu_CustomShaderUniform(curShader, 0x16, 4, blueGrade.arr);
    }
    else
    {
        emu_CustomShaderSet(contrastShader);
        emu_CustomShaderUniform(contrastShader, 0xf, 3, contrastMult.arr);
        emu_CustomShaderUniform(contrastShader, 0x10, 3, contrastAdd.arr);
    }

    renderQueue->QueueCommand(rqEnableDepthRead);
    {
        const int send = 0;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    emu_InternalDisableBlend();
    renderQueue->QueueCommand(rqSetCull);
    {
        const unsigned int send = 0;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();

    RQTexture *selected = RQTexture::GetSelected(0);
    backTarget->GetTexture()->Select(0);

    emu_glBegin(GL_TRIANGLE_STRIP);
    SetTargetCoords(false);
    emu_glEnd();

    emu_CustomShaderSet(NULL);

    if (wasDepthEnabled)
    {
        renderQueue->QueueCommand(rqEnableDepthRead);
        {
            const int send = 1;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
    }

    if (wasBlendEnabled)
        emu_InternalEnableBlend();
    else
        emu_InternalDisableBlend();

    if (selected)
        selected->Select(0);

    flushedSinceSwap = true;
}

void emu_SetAltRTContrast(GLfloat multR, GLfloat multG, GLfloat multB, GLfloat addR, GLfloat addG, GLfloat addB)
{
    usingGrading = false;
    contrastMult.Set(multR, multG, multB, 1.0f);
    contrastAdd.Set(addR, addG, addB, 0.0f);
}

void emu_SetAltRTGrading(const RQVector &rGrade, const RQVector &gGrade, const RQVector &bGrade)
{
    usingGrading = true;
    redGrade = rGrade;
    greenGrade = gGrade;
    blueGrade = bGrade;
}

void emu_SetAltBlurAmt(float amt)
{
    gradeBlur = amt;
}

void emu_DropAltRenderTarget()
{
    flushedSinceSwap = true;
    RQRenderTarget::Select(NULL, true);
    float clearColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    RQRenderTarget::Clear(CC_Depth, clearColor, 1.0f, 0);
}

void emu_SwapAltRenderTarget()
{
    if (!flushedSinceSwap)
        emu_FlushAltRenderTarget();
    flushedSinceSwap = false;
}

void emu_BindAltRenderTarget()
{
    if (RQHasCap(RQC_IsAdreno320))
    {
        RQRenderTarget::Select(hackTarget, false);
        float cc[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        RQRenderTarget::Clear(CC_Color, cc, 1.0f, 0);
    }
    RQRenderTarget::Select(backTarget, false);
}

void emu_BindShadowRenderTarget()
{
    if (NoRenderTarget && !shadowTarget)
        shadowTarget = RQRenderTarget::Create(16, 16, TCT_RGB_565, TDT_None);
    if (!shadowTarget)
        shadowTarget = RQRenderTarget::Create(renderWidth, renderHeight, TCT_RGB_565, backTarget);
    RQRenderTarget::Select(shadowTarget, false);
    float clearColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    RQRenderTarget::Clear(CC_Color, clearColor, 0.0f, 0);
}

void emu_ShutdownAltRenderTarget()
{
    RQRenderTarget::Select(NULL, false);
    if (hackTarget)
    {
        RQRenderTarget::Delete(hackTarget);
        hackTarget = NULL;
    }
    if (backTarget)
    {
        RQRenderTarget::Delete(backTarget);
        backTarget = NULL;
    }
    if (shadowTarget)
    {
        RQRenderTarget::Delete(shadowTarget);
        shadowTarget = NULL;
    }
    if (contrastShader)
    {
        emu_CustomShaderDelete(contrastShader);
        contrastShader = NULL;
    }
    if (gradingShader)
    {
        emu_CustomShaderDelete(gradingShader);
        gradingShader = NULL;
    }
    if (blurShader)
    {
        emu_CustomShaderDelete(blurShader);
        blurShader = NULL;
    }
}
