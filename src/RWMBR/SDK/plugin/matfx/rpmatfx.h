// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../src/plcore/bamatrix.h"

struct RpMaterial;

// defined in rpmatfx.cpp
RpMaterial *RpMatFXMaterialSetUVTransformMatrices(RpMaterial *material, RwMatrix *baseTransform,
                                                  RwMatrix *dualTransform);
