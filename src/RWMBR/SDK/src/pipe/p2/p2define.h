// Partial: declarations are added as decompiled units need them.
#pragma once

#include "p2core.h"

typedef RxPipeline RxLockedPipe;

// functions (defined in p2define.cpp)
RxPipeline *RxPipelineLock(RxPipeline *pipeline);
RxPipeline *RxLockedPipeAddFragment(RxPipeline *pipeline, RwUInt32 *firstIndex, RxNodeDefinition *nodeDef0, ...);
RxPipeline *RxLockedPipeUnlock(RxPipeline *pipeline);
RxPipelineNode *RxPipelineFindNodeByName(RxPipeline *pipeline, const RwChar *name, RxPipelineNode *start,
                                         RwInt32 *nodeIndex);
