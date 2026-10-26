// Partial: declarations are added as decompiled units need them.
#pragma once

#include "glinterface.h"
#include "stubbedgl.h"
#include "../../../OSWrapper/arch64define.h"

class EmuShader;
class RQMatrix;

// Which headers declared these isn't in the DWARF (this one, unconfirmed); defined in the files named
extern unsigned int curShaderStateFlags;  // ImplState.cpp
extern EmuShader *curAssignedShader;  // ImplShader.cpp
RQMatrix *GetCurrentTextureMatrix();  // EmuMatrices.cpp
GLboolean emu_IsAltDrawing();  // EmuRenderTarget.cpp
void emu_FlushAltRenderTarget();  // EmuRenderTarget.cpp
void emu_ArraysReset();  // ImplArrays.cpp
void emu_ArraysVertex(GLvoid *vertexData, GLuint bufferSize, GLuint vertexCount,
                      GLuint vertexStride);  // ImplArrays.cpp
void emu_ArraysVertexAttrib(GLuint attributeIndex, GLint numComponents, GLenum type, GLboolean normalize,
                            GLsizei offset);  // ImplArrays.cpp
void emu_ArraysIndices(GLvoid *indexData, GLenum type, GLuint count);  // ImplArrays.cpp
u_native emu_ArraysStore(GLboolean cpuSide, GLboolean claimCPUPtr);  // ImplArrays.cpp
void emu_ArraysDelete(u_native arrayRef);  // ImplArrays.cpp
void *emu_ArraysLock(u_native arrayRef);  // ImplArrays.cpp
void emu_ArraysUnlock(u_native arrayRef);  // ImplArrays.cpp
void emu_SkinSetMatrices(float *matrices, int count);  // EmuSkinning.cpp, unconfirmed
void emu_ArraysDrawStored(u_native arrayRef, GLenum mode);  // ImplArrays.cpp
void emu_ArraysDrawStoredSeparate(u_native indexRef, u_native vertexRef, GLenum mode, GLuint indexOffset,
                                  GLuint indexCount);  // ImplArrays.cpp
void emu_DisableAlphaModulate();  // EmuLighting.cpp
void emu_EnableAlphaModulate(float modValue);  // EmuLighting.cpp
void emu_glDisable(GLenum cap);  // EmuRenderState.cpp
void emu_glEnable(GLenum cap);  // EmuRenderState.cpp
void emu_glPushAndLoadMatrix(float *m);  // EmuMatrices.cpp
void emu_glPopMatrix();  // EmuMatrices.cpp
void emu_glMatrixMode(GLenum mode);  // EmuMatrices.cpp
void emu_glPushMatrix();  // EmuMatrices.cpp
void emu_glLoadIdentity();  // EmuMatrices.cpp
void emu_glScalef(GLfloat x, GLfloat y, GLfloat z);  // EmuMatrices.cpp
void emu_glScaled(GLdouble x, GLdouble y, GLdouble z);  // EmuMatrices.cpp
void emu_glTranslated(GLdouble x, GLdouble y, GLdouble z);  // EmuMatrices.cpp
void emu_glMultMatrixf(const GLfloat *m);  // EmuMatrices.cpp
void emu_ArraysDrawCurrent(GLenum mode);  // ImplArrays.cpp
void emu_SetSecondVertexColor(GLboolean enabled, GLfloat interpAmt);  // EmuCustomShader.cpp
void emu_SetEnvMap(void *texture, float coefficient, int mode);  // ImplEnvMap.cpp
void emu_ResetEnvMap();  // ImplEnvMap.cpp
void emu_glColorMaterial(GLenum face, GLenum mode);  // EmuImmRendering.cpp
void emu_glLightModelfv(GLenum pname, const GLfloat *params);  // EmuLighting.cpp
void emu_glLightf(GLenum light, GLenum pname, GLfloat param);  // EmuLighting.cpp
void emu_glLightfv(GLenum lightId, GLenum pname, const GLfloat *params);  // EmuLighting.cpp
void emu_glMaterialfv(GLenum face, GLenum pname, const GLfloat *params);  // EmuLighting.cpp
GLboolean emu_glIsEnabled(GLenum cap);  // EmuRenderState.cpp
void emu_glColor4fv(const GLfloat *v);  // EmuImmRendering.cpp
void emu_glBegin(GLenum mode);  // EmuImmRendering.cpp
void emu_glEnd();  // EmuImmRendering.cpp
void emu_glColor4ubv(const GLubyte *v);  // EmuImmRendering.cpp
void emu_glTexCoord2fv(const GLfloat *v);  // EmuImmRendering.cpp
void emu_glVertex3fv(const GLfloat *v);  // EmuImmRendering.cpp
GLboolean emu_ArraysGetShareResource();  // ImplArrays.cpp
void emu_SetTextureMatrixEnabled(float *values, GLboolean with);  // EmuCustomShader.cpp
extern bool emu_InternalBlendEnabled;  // ImplInternal.cpp

// inline (emuinternal.h line 26 in the DWARF); the body is from its users (RxOpenGLMeshInstanceData::DrawStored)
inline bool emu_InternalGetBlend()
{
    return emu_InternalBlendEnabled;
}
