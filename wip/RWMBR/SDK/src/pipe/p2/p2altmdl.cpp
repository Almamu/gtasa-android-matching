// Not matching yet: 2 of 3 functions match. _rxEmbeddedPacketBetweenNodes (4 bytes short) differs only in the base
// register of the cluster-clearing loop: the original's pointer points at the cluster's numAlloced and reaches the
// other fields with negative offsets, ours at the cluster's start. Tried: index or pointer loops, do-while/for/while
// shapes, a signed counter, the clearing stores in other orders; (2026-10-31) the cluster as &clusters[n - 1],
// &clusters[n] - 1, clusters - 1 + n and (&clusters[-1])[n], and n counting from numClusters - 1. Its whole body is
// one macro in the original (every row is line 212, column 5; the DWARF's blocks hold outputIndex, nodeTo, packet,
// outputMask and n, no cluster pointer).
// _rxPacketDestroy matches with its cluster pointer started at clusters[-1] and advanced at the top of the loop body.
// The DWARF backs a pointer that isn't the loop's induction variable: `cl` has no location in the original (out of
// line and inlined), while a pointer started at clusters[0] and advanced at the bottom keeps one (it is the IV) and
// gives the IV at the cluster's start; the original's pointer set-up and increment have no rows of their own (266:5,
// the `do`, and 270:12, `--n`: instructions loop strength reduction made). The clearing is one macro (every row of the
// body is line 268, column 9).
#include "p2altmdl.h"
#include "p2heap.h"

// Clears one cluster of a packet (a macro: its body has one line row; the name is ours)
#define RXPACKETCLUSTERRESET(_cl) \
    { \
        if ((_cl)->clusterRef != NULL) \
        { \
            if ((_cl)->data != NULL && !((_cl)->flags & rxCLFLAGS_EXTERNAL)) \
            { \
                RxHeapFree(_rxHeapGlobal, (_cl)->data); \
            } \
            (_cl)->flags = 0; \
            (_cl)->stride = 0; \
            (_cl)->data = NULL; \
            (_cl)->numAlloced = 0; \
            (_cl)->numUsed = 0; \
            (_cl)->clusterRef = NULL; \
        } \
    }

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
                            RXPACKETCLUSTERRESET(&packet->clusters[n - 1]);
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
    RxPipeline *pipeline;
    RwUInt32 n;
    RxCluster *cl;

    pipeline = packet->pipeline;
    pipeline->embeddedPacketState = rxPKST_UNUSED;

    n = packet->numClusters;
    cl = &packet->clusters[-1];
    do
    {
        cl++;
        RXPACKETCLUSTERRESET(cl);
    } while (--n);

    packet->flags = 0;
}
