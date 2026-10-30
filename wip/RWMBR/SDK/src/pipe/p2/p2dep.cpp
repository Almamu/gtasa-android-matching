// Not matching yet: a first draft from the binary, 0 of 2 functions match. _rxChaseDependencies is 2498 bytes
// against 2552 and _PropDownElimPath 260 against 258. The structure (the five inlined passes, the helpers and
// their source order, the error codes returned) follows the original; what's left is code shape: the
// cluster-of-interest search keeps a scaled index and a separate counter in the original, and
// _PropDownElimPath keeps the output index in r11 across the recursive call.
// _PropDownElimPath (2026-10-30): the original's _IoSpecSearch4Cluster loop keeps a 4*i induction variable (the
// address is (4i)*3, and 4n is reused for outputClusters[n]) and has no n == numClustersOfInterest compare; a
// break-and-return-i form, a ternary or if/else in either polarity, and a pointer to the chosen entry didn't help.
#include "p2core.h"
#include "p2define.h"
#include "p2resort.h"
#include "../../plcore/baerr.h"
#include "../../plcore/rwdbgerr.h"

#include <string.h>

static rxReq *_ReqCreate(RxPipelineNode *node, RwUInt32 numClusters)
{
    rxReq *req;

    req = (rxReq *)StalacTiteAlloc(sizeof(rxReq));
    if (req == NULL)
    {
        return NULL;
    }

    req->reqentries = (RwReqEntry *)StalacTiteAlloc(numClusters * sizeof(RwReqEntry));
    if (req->reqentries == NULL)
    {
        return NULL;
    }

    req->numused = 0;
    req->numalloced = numClusters;
    req->node = node;
    req->unavailslots = 0;

    return req;
}

static RwReqEntry *_ReqSearch4Cluster(rxReq *req, RxClusterDefinition *clusterDef)
{
    {
        RwUInt32 n;
        RwReqEntry *reqentry = req->reqentries;

        for (n = 0; n < req->numused; n++)
        {
            if (reqentry->clusterDef == clusterDef)
            {
                return reqentry;
            }

            reqentry++;
        }
    }

    return NULL;
}

static RwReqEntry *_ReqAddEntry(rxReq *req, RxClusterDefinition *clusterDef, RxClusterValidityReq required,
                                RwUInt32 inputs, RxPipelineNode *originatingNode)
{
    RwReqEntry *reqentry;

    reqentry = _ReqSearch4Cluster(req, clusterDef);

    if (reqentry != NULL)
    {
        if (required == rxCLREQ_REQUIRED)
        {
            reqentry->originatingNode = originatingNode;

            reqentry->required = rxCLREQ_REQUIRED;
        }

        return reqentry;
    }

    reqentry = &req->reqentries[req->numused];
    req->numused++;

    reqentry->clusterDef = clusterDef;
    reqentry->required = required;
    reqentry->inputs = inputs;
    reqentry->st = NULL;
    reqentry->next = NULL;
    reqentry->req = req;
    reqentry->outbf = 0;
    reqentry->assignedslot = (RwUInt32)-1;
    reqentry->originatingNode = originatingNode;

    return reqentry;
}

static void _ReqDeleteEntry(rxReq *req, RwReqEntry *reqentry)
{
    if (reqentry != &req->reqentries[req->numused - 1])
    {
        *reqentry = req->reqentries[req->numused - 1];
    }

    req->numused--;
}

static RwUInt32 _IoSpecSearch4Cluster(RxIoSpec *iospec, RxClusterDefinition *clusterDef)
{
    RwUInt32 i;

    for (i = 0; i < iospec->numClustersOfInterest; i++)
    {
        if (iospec->clustersOfInterest[i].clusterDef == clusterDef)
        {
            return i;
        }
    }

    return iospec->numClustersOfInterest;
}

static void _PropDownElimPath(RxPipeline *pipeline, RxPipelineNode *node, RxClusterDefinition *clusterDef)
{
    RwUInt32 i;
    RxIoSpec *iospec = &node->nodeDef->io;
    RwReqEntry *reqentry = _ReqSearch4Cluster(node->topSortData->req, clusterDef);

    if (reqentry != NULL)
    {
        reqentry->inputs--;

        if (reqentry->inputs == 0)
        {
            _ReqDeleteEntry(node->topSortData->req, reqentry);

            for (i = 0; i < node->numOutputs; i++)
            {
                if (node->outputs[i] != (RwUInt32)-1)
                {
                    RxOutputSpec *outspec = &node->nodeDef->io.outputs[i];
                    RwUInt32 n = _IoSpecSearch4Cluster(iospec, clusterDef);
                    RxClusterValid presinout;

                    if (n != iospec->numClustersOfInterest)
                    {
                        presinout = outspec->outputClusters[n];
                    }
                    else
                    {
                        presinout = outspec->allOtherClusters;
                    }

                    if (presinout == rxCLVALID_NOCHANGE)
                    {
                        _PropDownElimPath(pipeline, &pipeline->nodes[node->outputs[i]], clusterDef);
                    }
                }
            }
        }
    }
}

static RwScopeTrace *_ScopeTraceCreate(RwScopeTrace **headref)
{
    RwScopeTrace *st = (RwScopeTrace *)StalacTiteAlloc(sizeof(RwScopeTrace));

    if (st != NULL)
    {
        st->head = NULL;
        st->continuation = NULL;
        st->next = *headref;
        st->parent = NULL;
        *headref = st;
    }

    return st;
}

static void _ScopeTraceAddEntry(RwScopeTrace *scopetrace, RwReqEntry *reqentry)
{
    reqentry->next = scopetrace->head;
    scopetrace->head = reqentry;
}

static void _ScopeTraceMerge(RwScopeTrace **headref, RwScopeTrace *p, RwScopeTrace *q)
{
    RwScopeTrace *proot, *qroot;

    proot = p;
    while (proot->parent != NULL)
    {
        proot = proot->parent;
    }

    qroot = q;
    while (qroot->parent != NULL)
    {
        qroot = qroot->parent;
    }

    if (proot != qroot)
    {
        RwScopeTrace *prootfinalpage = proot;

        while (prootfinalpage->continuation != NULL)
        {
            prootfinalpage = prootfinalpage->continuation;
        }

        prootfinalpage->continuation = qroot;

        qroot->parent = proot;

        while (*headref != qroot)
        {
            headref = &(*headref)->next;
        }

        *headref = qroot->next;
    }
}

static RwUInt32 _PropagateDependenciesAndKillDeadPaths(RxPipeline *pipeline)
{
    RwUInt32 i, j, k;
    RxPipelineNode *node;
    RwUInt32 numUniqueClusters;

    i = pipeline->numNodes;
    node = &pipeline->nodes[i - 1];

    do
    {
        for (j = 0; j < node->nodeDef->io.numClustersOfInterest; j++)
        {
            RxClusterDefinition *cluster = node->nodeDef->io.clustersOfInterest[j].clusterDef;

            if (cluster == NULL)
            {
                RWERROR((E_RX_DEP_NULLCLUSTERDEF, node->nodeDef->name));
                return E_RX_DEP_NULLCLUSTERDEF;
            }

            for (k = j + 1; k < node->nodeDef->io.numClustersOfInterest; k++)
            {
                RxClusterDefinition *cluster2 = node->nodeDef->io.clustersOfInterest[k].clusterDef;

                if (cluster == cluster2)
                {
                    RWERROR((E_RX_DEP_DUPLICATECLUSTERDEFS, node->nodeDef->name, cluster->name));
                    return E_RX_DEP_DUPLICATECLUSTERDEFS;
                }
            }
        }

        numUniqueClusters = PipelineCalcNumUniqueClusters(pipeline);
        node->topSortData->req = _ReqCreate(node, numUniqueClusters);
        if (node->topSortData->req == NULL)
        {
            RWERROR((E_RX_DEP_OUTOFMEMORY));
            return E_RX_DEP_OUTOFMEMORY;
        }

        for (j = 0; j < node->numOutputs; j++)
        {
            if (node->outputs[j] != (RwUInt32)-1)
            {
                RxPipelineNode *outnode = &pipeline->nodes[node->outputs[j]];

                for (k = 0; k < outnode->topSortData->req->numused; k++)
                {
                    RwReqEntry *reqentry = &outnode->topSortData->req->reqentries[k];
                    RxClusterValid presinout;
                    RwUInt32 n = _IoSpecSearch4Cluster(&node->nodeDef->io, reqentry->clusterDef);

                    if (n != node->nodeDef->io.numClustersOfInterest)
                    {
                        presinout = node->nodeDef->io.outputs[j].outputClusters[n];
                    }
                    else
                    {
                        presinout = node->nodeDef->io.outputs[j].allOtherClusters;
                    }

                    if (presinout == rxCLVALID_NOCHANGE)
                    {
                        if (_ReqAddEntry(node->topSortData->req, reqentry->clusterDef, reqentry->required,
                                         node->topSortData->numIns, reqentry->originatingNode) == NULL)
                        {
                            RWERROR((E_RX_DEP_OUTOFMEMORY));
                            return E_RX_DEP_OUTOFMEMORY;
                        }
                    }
                    else if (reqentry->required == rxCLREQ_REQUIRED)
                    {
                        if (presinout != rxCLVALID_VALID)
                        {
                            RWERROR((E_RX_DEP_DEPENDENCIESMISMATCH, reqentry->clusterDef->name,
                                     reqentry->originatingNode->nodeDef->name, node->nodeDef->name, j,
                                     node->nodeDef->io.outputs[j].name));
                            return E_RX_DEP_DEPENDENCIESMISMATCH;
                        }
                    }
                    else if (presinout == rxCLVALID_INVALID)
                    {
                        _PropDownElimPath(pipeline, outnode, reqentry->clusterDef);
                    }
                }
            }
        }

        for (j = 0; j < node->nodeDef->io.numClustersOfInterest; j++)
        {
            if (node->nodeDef->io.inputRequirements[j] != rxCLREQ_DONTWANT)
            {
                if (_ReqAddEntry(node->topSortData->req, node->nodeDef->io.clustersOfInterest[j].clusterDef,
                                 node->nodeDef->io.inputRequirements[j], node->topSortData->numIns, node) == NULL)
                {
                    RWERROR((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }
            }
        }

        node--;
    } while (--i);

    return 0;
}

static RwUInt32 _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(RxPipeline *pipeline)
{
    RwUInt32 i, j, k;
    RxPipelineNode *node;

    i = pipeline->numNodes;
    node = pipeline->nodes;

    do
    {
        RxIoSpec *iospec = &node->nodeDef->io;

        for (j = 0; j < iospec->numClustersOfInterest; j++)
        {
            if (iospec->clustersOfInterest[j].forcePresent != rxCLALLOWABSENT)
            {
                if (_ReqAddEntry(node->topSortData->req, iospec->clustersOfInterest[j].clusterDef, rxCLREQ_DONTWANT, 1,
                                 node) == NULL)
                {
                    RWERROR((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }
            }
        }

        for (j = 0; j < node->numOutputs; j++)
        {
            if (node->outputs[j] != (RwUInt32)-1)
            {
                RxPipelineNode *outnode = &pipeline->nodes[node->outputs[j]];

                for (k = 0; k < outnode->topSortData->req->numused; k++)
                {
                    RxClusterDefinition *clusterDef = outnode->topSortData->req->reqentries[k].clusterDef;
                    RxClusterValid presinout;
                    RwUInt32 n = _IoSpecSearch4Cluster(iospec, clusterDef);

                    if (n != iospec->numClustersOfInterest)
                    {
                        presinout = iospec->outputs[j].outputClusters[n];
                    }
                    else
                    {
                        presinout = iospec->outputs[j].allOtherClusters;
                    }

                    if (presinout != rxCLVALID_INVALID)
                    {
                        RwReqEntry *drivingreqe;

                        if (presinout == rxCLVALID_NOCHANGE)
                        {
                            drivingreqe = _ReqSearch4Cluster(node->topSortData->req, clusterDef);
                        }
                        else
                        {
                            drivingreqe = _ReqAddEntry(node->topSortData->req, clusterDef, rxCLREQ_DONTWANT, 1, node);
                            if (drivingreqe == NULL)
                            {
                                RWERROR((E_RX_DEP_OUTOFMEMORY));
                                return E_RX_DEP_OUTOFMEMORY;
                            }
                        }

                        if (drivingreqe != NULL)
                        {
                            drivingreqe->outbf |= 1 << j;
                        }
                    }
                }
            }
        }

        node++;
    } while (--i);

    return 0;
}

static RwUInt32 _TraceClusterScopes(RxPipeline *pipeline, RwScopeTrace **stheadref)
{
    RxPipelineNode *node;
    RwUInt32 i, j, k;

    i = pipeline->numNodes;
    node = pipeline->nodes;

    do
    {
        for (k = 0; k < node->topSortData->req->numused; k++)
        {
            RwReqEntry *reqentry = &node->topSortData->req->reqentries[k];

            if (reqentry->st == NULL)
            {
                reqentry->st = _ScopeTraceCreate(stheadref);
                if (reqentry->st == NULL)
                {
                    RWERROR((E_RX_DEP_OUTOFMEMORY));
                    return E_RX_DEP_OUTOFMEMORY;
                }

                _ScopeTraceAddEntry(reqentry->st, reqentry);
            }
        }

        for (j = 0; j < node->numOutputs; j++)
        {
            if (node->outputs[j] != (RwUInt32)-1)
            {
                RxPipelineNode *outnode = &pipeline->nodes[node->outputs[j]];

                for (k = 0; k < outnode->topSortData->req->numused; k++)
                {
                    RwReqEntry *reqentry = &outnode->topSortData->req->reqentries[k];

                    if (reqentry->required != rxCLREQ_DONTWANT)
                    {
                        RwReqEntry *drivingreqe = _ReqSearch4Cluster(node->topSortData->req, reqentry->clusterDef);

                        if (drivingreqe != NULL && (drivingreqe->outbf & (1 << j)))
                        {
                            if (reqentry->st != NULL)
                            {
                                _ScopeTraceMerge(stheadref, reqentry->st, drivingreqe->st);
                            }
                            else
                            {
                                _ScopeTraceAddEntry(drivingreqe->st, reqentry);
                                reqentry->st = drivingreqe->st;
                            }
                        }
                    }
                }
            }
        }

        node++;
    } while (--i);

    return 0;
}

static RwUInt32 _AssignClusterSlots(RxPipeline *pipeline, RwScopeTrace **stheadref)
{
    RwUInt32 numslotsused = 0;
    RwScopeTrace *st;

    for (st = *stheadref; st != NULL; st = st->next)
    {
        RwScopeTrace *st2;
        RwUInt32 unavailslots = 0;
        RwUInt32 assignedslot;

        st2 = st;
        do
        {
            RwReqEntry *reqentry;

            for (reqentry = st2->head; reqentry != NULL; reqentry = reqentry->next)
            {
                unavailslots |= reqentry->req->unavailslots;
            }

            st2 = st2->continuation;
        } while (st2 != NULL);

        assignedslot = 0;
        while (unavailslots & 1)
        {
            assignedslot++;
            unavailslots >>= 1;
        }

        st2 = st;
        do
        {
            RwReqEntry *reqentry;

            for (reqentry = st2->head; reqentry != NULL; reqentry = reqentry->next)
            {
                reqentry->assignedslot = assignedslot;
                reqentry->req->unavailslots |= 1 << assignedslot;
            }

            st2 = st2->continuation;
        } while (st2 != NULL);

        if (assignedslot >= numslotsused)
        {
            numslotsused = assignedslot + 1;
        }
    }

    pipeline->packetNumClusterSlots = numslotsused;

    return 0;
}

typedef void (*EnumPipelineClustersCallBack)(RxClusterDefinition *, RwUInt32, void *);

static RwUInt32 _EnumPipelineClusters(RwScopeTrace *head, EnumPipelineClustersCallBack fp, void *callbackprivatedata)
{
    RwScopeTrace *st;
    RwUInt32 numpipelineclusters = 0;

    for (st = head; st != NULL; st = st->next)
    {
        RwScopeTrace *stdedupe;

        for (stdedupe = head; stdedupe != st; stdedupe = stdedupe->next)
        {
            if (stdedupe->head->clusterDef == st->head->clusterDef)
            {
                break;
            }
        }

        if (stdedupe == st)
        {
            if (fp != NULL)
            {
                fp(st->head->clusterDef, numpipelineclusters, callbackprivatedata);
            }

            numpipelineclusters++;
        }
    }

    return numpipelineclusters;
}

static RwUInt32 _CountHeadNodeRqdsAndOpts(RxPipeline *pipeline)
{
    RxPipelineNode *node = &pipeline->nodes[0];
    RwUInt32 i, count = 0;

    for (i = 0; i < node->topSortData->req->numused; i++)
    {
        RxClusterValidityReq required = node->topSortData->req->reqentries[i].required;

        if (required == rxCLREQ_REQUIRED || required == rxCLREQ_OPTIONAL)
        {
            count++;
        }
    }

    return count;
}

static void _WriteHeadNodeRqdsAndOpts2PipelineRequirements(RxPipeline *pipeline)
{
    RwUInt32 i, count = 0;
    RxPipelineNode *node = &pipeline->nodes[0];

    for (i = 0; i < node->topSortData->req->numused; i++)
    {
        RwReqEntry *reqcl = &node->topSortData->req->reqentries[i];

        if (reqcl->required == rxCLREQ_REQUIRED || reqcl->required == rxCLREQ_OPTIONAL)
        {
            pipeline->inputRequirements[count].clusterDef = reqcl->clusterDef;
            pipeline->inputRequirements[count].rqdOrOpt = reqcl->required;
            pipeline->inputRequirements[count].slotIndex = reqcl->assignedslot;
            count++;
        }
    }

    pipeline->numInputRequirements = count;

    _rx_rxRadixExchangeSort(pipeline->inputRequirements, count, sizeof(RxPipelineRequiresCluster), 0, 0, 0xFFFFFFFF);
}

static void _MyEnumPipelineClustersCallBack(RxClusterDefinition *clusterdef, RwUInt32 pipelineclusterindex, void *data)
{
    RxPipelineCluster *pipelineCluster = (RxPipelineCluster *)StalacMiteAlloc(sizeof(RxPipelineCluster));

    pipelineCluster->clusterRef = clusterdef;
    pipelineCluster->creationAttributes = clusterdef->defaultAttributes;

    if (*(RxPipelineCluster **)data == NULL)
    {
        *(RxPipelineCluster **)data = pipelineCluster;
    }
}

static RwUInt32 _ForAllNodesWriteClusterAllocations(RxPipeline *pipeline, RwScopeTrace *stHead)
{
    RxPipelineCluster *pipelineClusters;
    RwUInt8 *titeBase, *miteBase;
    RwUInt32 i, j, k;
    RwUInt32 slotsContinueAND;
    RwUInt32 numPipelineClusters;
    RwUInt32 numPipelineRequiresClusters;

    numPipelineRequiresClusters = _CountHeadNodeRqdsAndOpts(pipeline);

    numPipelineClusters = _EnumPipelineClusters(stHead, NULL, NULL);

    titeBase = (RwUInt8 *)StalacTiteAlloc(0);

    miteBase = (RwUInt8 *)StalacMiteAlloc(0);

    memset(miteBase, 0, titeBase - miteBase);

    pipeline->embeddedPacket =
        (RxPacket *)StalacMiteAlloc(pipeline->packetNumClusterSlots != 0
                                        ? sizeof(RxPacket) + (pipeline->packetNumClusterSlots - 1) * sizeof(RxCluster)
                                        : sizeof(RxPacket));

    pipeline->embeddedPacket->numClusters = (RwUInt16)pipeline->packetNumClusterSlots;
    pipeline->embeddedPacket->pipeline = pipeline;
    pipeline->embeddedPacketState = rxPKST_PACKETLESS;

    pipelineClusters = NULL;
    _EnumPipelineClusters(stHead, _MyEnumPipelineClustersCallBack, &pipelineClusters);

    for (i = 0; i < pipeline->numNodes; i++)
    {
        RxPipelineNode *node = &pipeline->nodes[i];

        if (pipeline->packetNumClusterSlots != 0)
        {
            node->slotClusterRefs =
                (RxPipelineCluster **)StalacMiteAlloc(pipeline->packetNumClusterSlots * sizeof(RxPipelineCluster *));
        }

        node->slotsContinue =
            (RwUInt32 *)StalacMiteAlloc(sizeof(RwUInt32) + pipeline->packetNumClusterSlots * sizeof(RwUInt32));

        if (node->nodeDef->io.numClustersOfInterest != 0)
        {
            node->inputToClusterSlot =
                (RwUInt32 *)StalacMiteAlloc(node->nodeDef->io.numClustersOfInterest * sizeof(RwUInt32));
        }

        if (node->nodeDef->pipelineNodePrivateDataSize != 0)
        {
            node->privateData = StalacMiteAlloc((node->nodeDef->pipelineNodePrivateDataSize + 3) & ~3);
        }

        slotsContinueAND = 0xFFFFFFFF;

        for (j = 0; j < node->topSortData->req->numused; j++)
        {
            RwReqEntry *reqentry = &node->topSortData->req->reqentries[j];
            RxPipelineCluster *pipelineCluster = NULL;

            for (k = 0; k < numPipelineClusters; k++)
            {
                if (pipelineClusters[k].clusterRef == reqentry->clusterDef)
                {
                    pipelineCluster = &pipelineClusters[k];
                    break;
                }
            }

            node->slotClusterRefs[reqentry->assignedslot] = pipelineCluster;

            node->slotsContinue[reqentry->assignedslot + 1] = reqentry->outbf;

            slotsContinueAND &= reqentry->outbf;
        }

        node->slotsContinue[0] = slotsContinueAND;

        for (j = 0; j < node->nodeDef->io.numClustersOfInterest; j++)
        {
            node->inputToClusterSlot[j] = (RwUInt32)-1;
            for (k = 0; k < pipeline->packetNumClusterSlots; k++)
            {
                if (node->slotClusterRefs[k] != NULL &&
                    node->slotClusterRefs[k]->clusterRef == node->nodeDef->io.clustersOfInterest[j].clusterDef)
                {
                    node->inputToClusterSlot[j] = k;
                    break;
                }
            }
        }
    }

    if (numPipelineRequiresClusters != 0)
    {
        pipeline->inputRequirements = (RxPipelineRequiresCluster *)StalacMiteAlloc(numPipelineRequiresClusters *
                                                                                   sizeof(RxPipelineRequiresCluster));
    }

    _WriteHeadNodeRqdsAndOpts2PipelineRequirements(pipeline);

    return 0;
}

RwUInt32 _rxChaseDependencies(RxPipeline *pipeline)
{
    RwScopeTrace *sthead = NULL;
    RwUInt32 result;

    result = _PropagateDependenciesAndKillDeadPaths(pipeline);
    if (result != 0)
    {
        return result;
    }

    result = _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(pipeline);
    if (result != 0)
    {
        return result;
    }

    result = _TraceClusterScopes(pipeline, &sthead);
    if (result != 0)
    {
        return result;
    }

    result = _AssignClusterSlots(pipeline, &sthead);
    if (result != 0)
    {
        return result;
    }

    result = _ForAllNodesWriteClusterAllocations(pipeline, sthead);

    return result;
}
