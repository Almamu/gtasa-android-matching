// Partial: declarations are added as decompiled units need them.
#pragma once

// the ES2 units take OpenGL ES 2's types from the NDK's headers (the DWARF's GLenum is gl2.h's)
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <EGL/egl.h>
#include "../RenderQueue.h"

// defined in RQES2Texture.cpp
void ES2InitTextures();

// defined in RQES2Texture.cpp
void ES2BindActiveTextures();

// defined in RQES2Misc.cpp
extern int RQMaxBones;
