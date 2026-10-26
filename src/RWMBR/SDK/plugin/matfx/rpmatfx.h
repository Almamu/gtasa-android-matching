// Partial: declarations are added as decompiled units need them.
#pragma once

#include "effectPipes.h"
#include "matfx.h"
#include "../../src/plcore/bamatrix.h"
#include "../../world/bamateri.h"

// defined in rpmatfx.cpp
extern "C" RwInt32 MatFXMaterialDataOffset;

#define MATFXMATERIALGETDATA(_material) ((rpMatFXMaterialData **)(((RwUInt8 *)(_material)) + MatFXMaterialDataOffset))

RpMatFXMaterialFlags RpMatFXMaterialGetEffects(const RpMaterial *material);
RpMaterial *RpMatFXMaterialSetUVTransformMatrices(RpMaterial *material, RwMatrix *baseTransform,
                                                  RwMatrix *dualTransform);
RpMaterial *RpMatFXMaterialSetEffects(RpMaterial *material, RpMatFXMaterialFlags flags);
RpMaterial *RpMatFXMaterialSetEnvMapFrame(RpMaterial *material, RwFrame *frame);
RpMaterial *RpMatFXMaterialSetEnvMapCoefficient(RpMaterial *material, RwReal coef);
RwStream *_rpMatFXStreamWriteTexture(RwStream *stream, const RwTexture *texture);
RwStream *_rpMatFXStreamReadTexture(RwStream *stream, RwTexture **texture);
RwUInt32 _rpMatFXStreamSizeTexture(const RwTexture *texture);
RwTexture *_rpMatFXTextureMaskCreate(const RwTexture *baseTexture, const RwTexture *maskTexture);
