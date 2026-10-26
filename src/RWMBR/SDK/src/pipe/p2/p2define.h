// Partial: declarations are added as decompiled units need them.
#pragma once

#include "p2core.h"

typedef RxPipeline RxLockedPipe;

typedef struct P2MemoryLimits P2MemoryLimits;

struct P2MemoryLimits
{
    RwUInt8 *StalacTiteBase;
    RwUInt8 *StalacMiteBase;
};

typedef struct tagTopSortData TopSortData;

struct tagTopSortData
{
    RxPipeline *pipeline;
    RwUInt32 nodesArraySlot;
};

// RenderWare's (a macro, not in the DWARF)
#define RXNODEMAXCLUSTERSOFINTEREST 32

// functions (defined in p2define.cpp)
void *StalacTiteAlloc(RwUInt32 size);
void *StalacMiteAlloc(RwUInt32 size);
RwUInt32 PipelineCalcNumUniqueClusters(RxPipeline *pipeline);
RxNodeDefinition *RxPipelineNodeCloneDefinition(RxPipelineNode *node, RxClusterDefinition *cluster2add);
RwUInt32 *RxPipelineNodeFindOutputByName(RxPipelineNode *node, const RwChar *outputname);
RwUInt32 *RxPipelineNodeFindOutputByIndex(RxPipelineNode *node, RwUInt32 outputindex);
RxPipelineNode *RxPipelineNodeFindInput(RxPipelineNode *node);
RxPipeline *RxPipelineNodeRequestCluster(RxPipeline *pipeline, RxPipelineNode *node, RxClusterDefinition *clusterDef);
RxPipeline *RxPipelineNodeReplaceCluster(RxPipeline *pipeline, RxPipelineNode *node, RxClusterDefinition *oldClusterDef,
                                         RxClusterDefinition *newClusterDef);
void *RxPipelineNodeCreateInitData(RxPipelineNode *node, RwUInt32 size);
void *RxPipelineNodeGetInitData(RxPipelineNode *node);
RxPipeline *RxLockedPipeUnlock(RxPipeline *pipeline);
RxPipeline *RxPipelineLock(RxPipeline *pipeline);
RxPipeline *RxPipelineClone(RxPipeline *pipeline);
RxPipelineNode *RxPipelineFindNodeByName(RxPipeline *pipeline, const RwChar *name, RxPipelineNode *start,
                                         RwInt32 *nodeIndex);
RxPipelineNode *RxPipelineFindNodeByIndex(RxPipeline *pipeline, RwUInt32 nodeindex);
RxPipeline *RxLockedPipeAddFragment(RxPipeline *pipeline, RwUInt32 *firstIndex, RxNodeDefinition *nodeDef0, ...);
RxPipeline *RxLockedPipeReplaceNode(RxPipeline *pipeline, RxPipelineNode *node, RxNodeDefinition *nodeDef);
RxPipeline *RxLockedPipeDeleteNode(RxPipeline *pipeline, RxPipelineNode *node);
RxPipeline *RxLockedPipeSetEntryPoint(RxPipeline *pipeline, RxPipelineNode *in);
RxPipelineNode *RxLockedPipeGetEntryPoint(RxPipeline *pipeline);
RxPipeline *RxLockedPipeAddPath(RxPipeline *pipeline, RwUInt32 *out, RxPipelineNode *in);
RxPipeline *RxLockedPipeDeletePath(RxPipeline *pipeline, RwUInt32 *out, RxPipelineNode *in);
RxPipeline *RxPipelineInsertDebugNode(RxPipeline *pipeline, RxPipelineNode *before, RxPipelineNode *after,
                                      RxNodeDefinition *debugNodeDef);

// defined in p2dep.cpp
RwUInt32 _rxChaseDependencies(RxPipeline *pipeline);
