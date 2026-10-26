#include "stubbedgl.h"
#include "emuinternal.h"
#include "emulight.h"
#include "../rq/RQMatrix.h"
#include "../rq/RenderQueue.h"
#include <string.h>

#define GL_DEPTH_TEST 0x0B71
#define GL_BLEND 0x0BE2
#define GL_TEXTURE_2D 0x0DE1
#define GL_MODELVIEW_MATRIX 0x0BA6
#define GL_PROJECTION_MATRIX 0x0BA7
#define GL_TEXTURE_MATRIX 0x0BA8

void emu_glEnable(GLenum cap)
{
    switch (cap)
    {
    case GL_DEPTH_TEST:
        EMU_QUEUE1(rqEnableDepthRead, unsigned int, 1)
        curEmulatorStateFlags |= 0x1000000;
        break;
    case GL_BLEND:
        emu_InternalEnableBlend();
        curEmulatorStateFlags |= 0x4000000;
        break;
    case GL_LIGHTING:
        curShaderStateFlags |= 0x2;
        curEmulatorStateFlags |= 0x10000000;
        break;
    case GL_COLOR_MATERIAL:
        curEmulatorStateFlags |= 0x8000000;
        break;
    case GL_LIGHT0:
    case GL_LIGHT0 + 1:
    case GL_LIGHT0 + 2:
    case GL_LIGHT0 + 3:
    case GL_LIGHT0 + 4:
    case GL_LIGHT0 + 5:
    case GL_LIGHT0 + 6:
    case GL_LIGHT0 + 7:
        GetLight(cap - GL_LIGHT0)->SetActive(true);
        curEmulatorStateFlags |= 0x10000000;
        break;
    case GL_ALPHA_TEST:
        curShaderStateFlags |= 0x1;
        break;
    case GL_TEXTURE_2D:
        curShaderStateFlags |= 0x20;
        break;
    }
}

void emu_glDisable(GLenum cap)
{
    switch (cap)
    {
    case GL_DEPTH_TEST:
        EMU_QUEUE1(rqEnableDepthRead, unsigned int, 0)
        curEmulatorStateFlags &= ~0x1000000;
        break;
    case GL_BLEND:
        emu_InternalDisableBlend();
        curEmulatorStateFlags &= ~0x4000000;
        break;
    case GL_LIGHTING:
        curShaderStateFlags &= ~0x2;
        curEmulatorStateFlags |= 0x10000000;
        break;
    case GL_COLOR_MATERIAL:
        curEmulatorStateFlags &= ~0x8000000;
        break;
    case GL_LIGHT0:
    case GL_LIGHT0 + 1:
    case GL_LIGHT0 + 2:
    case GL_LIGHT0 + 3:
    case GL_LIGHT0 + 4:
    case GL_LIGHT0 + 5:
    case GL_LIGHT0 + 6:
    case GL_LIGHT0 + 7:
        GetLight(cap - GL_LIGHT0)->SetActive(false);
        curEmulatorStateFlags |= 0x10000000;
        break;
    case GL_TEXTURE_2D:
        curShaderStateFlags &= ~0x20;
        break;
    case GL_ALPHA_TEST:
        curShaderStateFlags &= ~0x1;
        break;
    }
}

GLboolean emu_glIsEnabled(GLenum cap)
{
    switch (cap)
    {
    case GL_LIGHT0:
    case GL_LIGHT0 + 1:
    case GL_LIGHT0 + 2:
    case GL_LIGHT0 + 3:
    case GL_LIGHT0 + 4:
    case GL_LIGHT0 + 5:
    case GL_LIGHT0 + 6:
    case GL_LIGHT0 + 7:
        return GetLight(cap - GL_LIGHT0)->IsActive();
    case GL_DEPTH_TEST:
        return (curEmulatorStateFlags & 0x1000000) != 0;
    case GL_BLEND:
        return emu_InternalGetBlend();
    case GL_LIGHTING:
        return (curShaderStateFlags & 0x2) != 0;
    case GL_COLOR_MATERIAL:
        return (curEmulatorStateFlags & 0x8000000) != 0;
    case GL_ALPHA_TEST:
        return (curShaderStateFlags & 0x1) != 0;
    }
    return GL_FALSE;
}

void emu_glGetFloatv(GLenum pname, GLfloat *params)
{
    RQMatrix *mat;
    switch (pname)
    {
    case GL_PROJECTION_MATRIX:
        mat = GetCurrentProjectionMatrix();
        break;
    case GL_TEXTURE_MATRIX:
        mat = GetCurrentViewMatrix();
        break;
    case GL_MODELVIEW_MATRIX:
        mat = GetCurrentObjectMatrix();
        break;
    default:
        return;
    }
    memcpy(params, mat->arr, sizeof(mat->arr));
}
