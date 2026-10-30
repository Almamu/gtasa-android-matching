// Not matching yet: 1 of 3 functions (_rxEmbeddedPacketBetweenPipelines) matches. _rxPacketDestroy (same size)
// and _rxEmbeddedPacketBetweenNodes (4 bytes short) differ only in the base register of the cluster-clearing
// loop: the original's pointer points at the cluster's clusterRef (numAlloced in _rxEmbeddedPacketBetweenNodes)
// and reaches the other fields with negative offsets, ours at the cluster's start. The copy inlined into
// _rxEmbeddedPacketBetweenPipelines matches. Tried: index or pointer loops, do-while/for/while shapes, a signed
// counter, the clearing stores in other orders.
// Also tried (2026-10-30): a pointer started at clusters[-1] and incremented at the top of the body matches
// _rxPacketDestroy exactly (the IV then points at clusterRef), but nothing in the line table supports it (the body
// is all on line 268, col 9, a macro; the increments are on 270 col 12, `while (--n);`), so it isn't used.
#include "p2altmdl.h"
#include "p2heap.h"

RxExecutionContext _rxExecCtxGlobal;

static void rxPacketCrossPipelineAlignClusters(RxPacket *packet, RxPipeline *toPipeline, RxPacket *oldPacket)
{
    RwUInt32 i, j;

    for (i = 0; i < toPipeline->numInputRequirements; i++)
    {
        RxPipelineRequiresCluster *reqs = toPipeline->inputRequirements;

        for (j = 0; j < oldPacket->numClusters; j++)
        {
            if (oldPacket->clusters[j].clusterRef != NULL &&
                oldPacket->clusters[j].clusterRef->clusterRef == reqs[i].clusterDef)
            {
                break;
            }
        }

        if (j != oldPacket->numClusters && oldPacket->clusters[j].data != NULL)
        {
            packet->clusters[reqs[i].slotIndex] = oldPacket->clusters[j];
            packet->clusters[reqs[i].slotIndex].clusterRef = toPipeline->nodes[0].slotClusterRefs[reqs[i].slotIndex];

            oldPacket->clusters[j].data = NULL;
        }
    }
}

void _rxEmbeddedPacketBetweenPipelines(RxPipeline *fromPipeline, RxPipeline *toPipeline)
{
    if (fromPipeline->embeddedPacketState > rxPKST_UNUSED)
    {
        RxPacket *oldPacket = fromPipeline->embeddedPacket;
        RxPacket *newPacket = toPipeline->embeddedPacket;

        rxPacketCrossPipelineAlignClusters(newPacket, toPipeline, oldPacket);

        _rxPacketDestroy(oldPacket);

        newPacket->slotClusterRefs = toPipeline->nodes[0].slotClusterRefs;
        newPacket->inputToClusterSlot = toPipeline->nodes[0].inputToClusterSlot;
        newPacket->slotsContinue = toPipeline->nodes[0].slotsContinue;

        toPipeline->embeddedPacketState = rxPKST_PENDING;
    }
}

RxPipelineNode *_rxEmbeddedPacketBetweenNodes(RxPipeline *pipeline, RxPipelineNode *nodeFrom, RwUInt32 whichOutput)
{
    RxPipelineNode *result;

    {
        RwUInt32 outputIndex = nodeFrom->outputs[whichOutput];

        if (outputIndex != (RwUInt32)-1)
        {
            RxPipelineNode *nodeTo = &pipeline->nodes[outputIndex];

            if (pipeline->embeddedPacketState > rxPKST_UNUSED)
            {
                RxPacket *packet = pipeline->embeddedPacket;
                RwUInt32 outputMask = 1 << whichOutput;

                if (!(packet->slotsContinue[0] & outputMask))
                {
                    RwUInt32 n = packet->numClusters;

                    do
                    {
                        if (!(packet->slotsContinue[n] & outputMask))
                        {
                            RxCluster *cl = &packet->clusters[n - 1];

                            if (cl->clusterRef != NULL)
                            {
                                if (cl->data != NULL && !(cl->flags & rxCLFLAGS_EXTERNAL))
                                {
                                    RxHeapFree(_rxHeapGlobal, cl->data);
                                }
                                cl->flags = 0;
                                cl->stride = 0;
                                cl->data = NULL;
                                cl->numAlloced = 0;
                                cl->numUsed = 0;
                                cl->clusterRef = NULL;
                            }
                        }
                    } while (--n);
                }

                packet->inputToClusterSlot = nodeTo->inputToClusterSlot;
                packet->slotsContinue = nodeTo->slotsContinue;
                packet->slotClusterRefs = nodeTo->slotClusterRefs;

                pipeline->embeddedPacketState = rxPKST_PENDING;
            }

            result = nodeTo;
        }
        else
        {
            result = NULL;
        }
    }

    return result;
}

void _rxPacketDestroy(RxPacket *packet)
{
    RxPipeline *pipeline = packet->pipeline;
    RwUInt32 n;
    RxCluster *cl;

    pipeline->embeddedPacketState = rxPKST_UNUSED;

    n = packet->numClusters;
    cl = &packet->clusters[0];
    do
    {
        if (cl->clusterRef != NULL)
        {
            if (cl->data != NULL && !(cl->flags & rxCLFLAGS_EXTERNAL))
            {
                RxHeapFree(_rxHeapGlobal, cl->data);
            }
            cl->flags = 0;
            cl->stride = 0;
            cl->data = NULL;
            cl->numAlloced = 0;
            cl->numUsed = 0;
            cl->clusterRef = NULL;
        }
        cl++;
    } while (--n);

    packet->flags = 0;
}
