// Partial: declarations are added as decompiled units need them.
#pragma once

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
void emu_ArraysIndices(GLvoid *indexData, GLenum type, GLuint count);  // ImplArrays.cpp
u_native emu_ArraysStore(GLboolean cpuSide, GLboolean claimCPUPtr);  // ImplArrays.cpp
void emu_ArraysDelete(u_native arrayRef);  // ImplArrays.cpp
