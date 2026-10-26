// Partial: declarations are added as decompiled units need them.
#pragma once

#include "RQEnums.h"

struct RQVertexAttributeDescription
{
    bool enabled;
    bool normalized;
    unsigned int count;
    unsigned int stride;
    unsigned int offset;
    RQVertexAttributeFormat format;
};
