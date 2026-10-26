#include <string.h>
#include "stubbedgl.h"

float skin_map[128][12];
int skin_num;
bool skin_dirty;

bool emu_InternalSkinMatricesDirty()
{
    return skin_dirty;
}

void emu_InternalSkinClearDirty()
{
    skin_dirty = false;
}

GLfloat *emu_InternalSkinGetMatrices()
{
    return &skin_map[0][0];
}

GLint emu_InternalSkinGetVectorCount()
{
    return skin_num * 3;
}

void emu_SkinSetMatrices(GLfloat *matrices, GLint numMatrices)
{
    memcpy(skin_map, matrices, numMatrices * 3 * 4 * sizeof(float));
    skin_num = numMatrices;
    skin_dirty = true;
}
