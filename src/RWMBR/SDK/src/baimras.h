// Partial: declarations are added as decompiled units need them.
#pragma once

#include "baimage.h"
#include "baraster.h"

// functions (defined in baimras.cpp)
RwImage *RwImageSetFromRaster(RwImage *image, RwRaster *raster);
RwRaster *RwRasterSetFromImage(RwRaster *raster, RwImage *image);
