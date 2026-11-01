// Work in progress: every function is drafted; 24 of the 31 out-of-line functions match (_rpMeshOptimise,
// RpMeshGet/SetTriStripMethod, RpTriStripPolygonFollowStrip, RpBuildMeshGenerateDefaultTriStrip,
// RpBuildMeshGenerateExhaustiveTriStrip, the Preprocess, DefaultIgnoreWinding and PreprocessIgnoreWinding
// wrappers, SortPolygons, SortPolygonsInTriListMesh, TriStripMarkTriUsed, _rpTriStripEdgeFindNext,
// TriStripBinEntryArrayCreate, _rpTriStripGetStrip, TriStripJoin, RpTriStripDefaultCost, RpTriStripMeshTunnel,
// _rpTriStripMeshCreate, RpTriStripMeshQuick, RpBuildMeshGenerateTriStrip, _rpTriListMeshGenerate, TriStripFollow
// (FAKEMATCH loop condition), _rpTriStripMeshCreateOutput). Left:
// - BuildMeshGenerateExhaustiveTriStrip (ours 2680 bytes, the original 2668, idiff 0.71): the only size left.
//   TriStripMeshGenerate (3184 bytes) is the original's code but for its calls to the static functions after
//   BuildMeshGenerateExhaustiveTriStrip (12 bytes off), and so is ExhaustiveIgnoreWinding's b.w.
// - _rpTriStripMeshCreateOutput is rebuilt from the line table and matches: the joining passes
//   are plain loops (the tail blocks before the loop head are only their last statements, placed there); the first
//   pass flips the winding and joins (`*indices = indices[-1]; indices++;` then `*indices++ = index1;`, the columns'
//   two styles) inside the found branch; `NULL == polygon2 ||` / `NULL == polygon3 ||` (the `||` columns); the
//   third StripIndex takes (indices[-3], index, testIndex); the index1 == indices[-2] / index2 == indices[-1] search
//   emits index1 / index2 (the old draft swapped them); `if (curr == end && winding)` and
//   `if (winding && curr == end)` (columns: the second operand's branch takes the condition's column); the last
//   pass flips the winding before emitting the index twice. _rpTriStripPolygonStripIndex starts with
//   `*index = index1;`: the original's inlined loops start the found-vertex phi from the index1 argument (an
//   uninitialised out value made testIndex live around the whole outer loop: 1936 bytes, idiff 0.24 -> 1834,
//   matching). The helpers' compares are written `index1 == polygon->vertIndex[i]` (columns).
// - TriStripMeshGenerate matches (but for the call offsets above). Its attempts loop is a label and two
//   `goto nextAttempt;`: the line table puts the loop body (`for (j = 0; ...)` 1231:13, `switch (currentAttempt++)`
//   1237:13) at the else block's depth, where a while or do loop would indent it; the while loop gave 3200 bytes
//   (an 8-byte larger frame in the original). The label's place (before `trisUsed = trisUsedTemp;`) isn't pinned
//   down: that statement leaves no row. The rest of the size and the frame slots came from DWARF evidence shared
//   with BuildMeshGenerateExhaustiveTriStrip: `RpMesh *outMeshInfo = NULL;` (the original's only location for it is
//   r10 at `outMeshes[i] = NULL`: a null pointer's dbg.value left dangling until the next use of that constant),
//   `triList = NULL;` after its RwFree and `x = NULL;` after the last three (the line gaps; they flip these allocas
//   off mem2reg's quick path, which puts tempTriPtr's phi before i's and swaps their spill slots as in the
//   original), numOutMeshes/numAllocatedOutMeshes initialised at their declarations and `triPointerIndex = 0;`
//   before the material loop (the DWARF's listing order), the last loop's memcpy size in meshSize (its r2 range;
//   the original has no second indexSize), `newStrip->stripSize = buildStrip->stripLen + revBuildStrip->stripLen
//   - 2` and `sizeof(RwUInt32) * buildStrip->stripLen` (columns), `**tempTriPtr++` (column 27) and
//   `while (NULL != stripList.head)` (column 34). Still unexplained there: cacheOffset has a location in ours and
//   none in the original (whose second bestOffset slot, sp+0x84, holds the cached value).
// - BuildMeshGenerateExhaustiveTriStrip: TriStripStripTrisExhaustive initialises trisUsed, nextEdge, firstEdge,
//   offset and bestLength (0: the DWARF's first range for it is const 0) at their declarations (the DWARF's listing
//   order). The 12 bytes are register allocation: the original keeps numTris in sl and spills bestLength, bestTri
//   and offset around the search loop's compare; ours gives sl to bestLength (the regalloc trace: offset, weight
//   0.98, evicts numTris, 0.58, from r10). No change to the search loop's statements moved it (the six orders of
//   the best-update, `bestLength < length`, `length` written four ways, `startTrisUsed = trisUsed;`,
//   `while (NULL != entry)`, `buildStrip = NULL;`/`revBuildStrip = NULL;` after the frees: all 2680). Unread
//   columns: TriStripFollow's call is at 1581:33 and the `+ 1` at 1590:43 (`length` spans more lines than ours).
// - TriStripFollow matches, but through a FAKEMATCH: `while (!nextIsLast && nextEdge)` with `nextIsLast = FALSE;`
//   on the turn path. The 6 missing bytes were the register coalescer's order: the original joins the not-last
//   path's copy of nextEdge (TriStripGetTriEdge's result) into the latch phi first, so the latch ends with
//   `mov r1, r0` and the turn path does `mov r0, r3`; with a plain `while (nextEdge)` the latch (3 CFG edges) is
//   joined before the copy-only not-last block (2 edges; RegisterCoalescer's compareMBBPriority takes the more
//   connected block first). Any shape that gives the not-last block a second predecessor (a tie at 3 edges, its
//   lower block number then wins) matches: IR surgery splitting the sunk `nextIsLast` compare back into its two
//   currentAttempt arms does too, and so does the loop condition. Neither is confirmed: the original's
//   `if (nextIsLast)` and `if (!otherIsLast)` compare-and-branch rows are line 0 (ours carry the ifs' lines, before
//   and after), and turnResult's TRUE location starts before the otherIsLast compare (+0x206, ours +0x20a), so the
//   real control structure around those tests is still unread (turnResult read in the loop condition matches too,
//   but gives it a const 1 range at the loop head that the original lacks). The v3 search compares
//   `vertIndex[k] != v1 && vertIndex[k] != v2`: written v2 first, v1 and v2 swapped registers (r9/r8), the rest
//   unchanged.
// - _rpTriStripMeshCreate matches with the degenerate test as one IR branch, `(v0 != v1) & (v1 != v2) & (v2 != v0)`
//   (one column, 2971:13, and isel splits it into the original's branches in the v2/v0, v0/v1, v1/v2 order): its
//   50% probability (against 25% for an `&&` chain's two branches) raises the edge search's frequency so that
//   testEdge evicts i rather than vertices (r8, not r6). RpTriStripMeshQuick matches with `if (!testFrame)` (a
//   select with the constant as the tied operand, so `length`'s 1 is CSE'd into it and hoisted between the j loop's
//   two tests), and the backward strip walk carrying curr and prev (`next = curr; curr = prev; prev = curr ?
//   RpTriStripPolygonFollowStrip(curr, next) : NULL;`, no `next = prev;`, declared `*prev, *curr, *next`), which
//   gives the forward walk's rotated loop the original's phi order.
// - Same size, register allocation only: RpBuildMeshGenerateTrivialTriStrip (the triangle pointer and the counter
//   swap registers). The loop is `while (--numStrips >= 0)`: the original's IV start has the `--`'s column (12).
//   Neither the phi order nor the use-list order of the triangle pointer's phi or of numTriangles (IR surgery,
//   every permutation) changes the allocation. The vertIndex loads have column 29 (ours 28): the right-hand side
//   starts one column later than `*FillStripInds++ = meshTriangles->...` puts it.
// - The single-exit vertex helpers: _rpTriStripPolygonSharedVertex2/3 and OtherSharedVertex2 jump to one return
//   (`goto found`) and OtherVertex breaks out of its loop: the original loads the returned vertIndex[i] again at a
//   single return point (one load after the phi of the addresses in _rpTriStripGetStrip), which an early `return`
//   inside the loops doesn't give (the found load is the compare's); a break-and-test form doesn't match either.
// - SortPolygonsInTriListMesh matches with maxVertex declared before i on line 335 (`maxVertex, i, numTriangles`,
//   `maxVertex, numTriangles, i` and `numTriangles, maxVertex, i` all match; nothing tells them apart).
#include "bameshop.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../src/baraster.h"
#include "../src/batextur.h"
#include "../src/plcore/baerr.h"
#include "../src/plcore/balibtyp.h"
#include "../src/plcore/bamemory.h"

typedef struct TriStripListEntry TriStripListEntry;

struct TriStripListEntry
{
    RwUInt16 *strip;
    RwUInt32 stripLen;
    RwUInt32 stripSize;
    TriStripListEntry *next;
};

typedef struct TriStripList TriStripList;

struct TriStripList
{
    TriStripListEntry *head;
};

typedef struct TriBinEntry TriBinEntry;

typedef struct Edge Edge;

struct Edge
{
    RwUInt16 v1;
    RwUInt16 v2;
    TriBinEntry *tri1;
    TriBinEntry *tri2;
    Edge *next;
};

struct TriBinEntry
{
    RwUInt32 tri;
    Edge *edge[3];
    TriBinEntry *next;
    TriBinEntry *prev;
    RwBool used;
    RwBool used2;
    RwUInt8 adjCount;
};

typedef struct TriBinList TriBinList;

struct TriBinList
{
    TriBinEntry *head;
};

typedef struct MeshOpFreeLists MeshOpFreeLists;

struct MeshOpFreeLists
{
    RwFreeList *binEntryFreeList;
    RwFreeList *edgeFreeList;
};

typedef struct RpMeshopStatic RpMeshopStatic;

struct RpMeshopStatic
{
    RpMeshHeader nullMeshHeader;
    RpTriStripMeshCallBack meshTristripMethod;
    void *data;
};

typedef struct _rpTriStripTunnelStack _rpTriStripTunnelStack;

struct _rpTriStripTunnelStack
{
    RpTriStripEdge *edge;
    RpTriStripPolygon *polygon;
    RwUInt32 length;
};

typedef struct _rpTriStripVertex _rpTriStripVertex;

struct _rpTriStripVertex
{
    RwUInt32 numEdges;
    RwLinkList triangleList;
};

typedef struct _rpTriStripEdge _rpTriStripEdge;

struct _rpTriStripEdge
{
    RpTriStripEdge *edge;
    RwLLLink inVertexLink;
};

// RenderWare's (not in the DWARF): a triangle is used for the current attempt
#define TRIFREE(tri) ((currentAttempt <= 3) ? ((tri) && !(tri)->used2) : ((tri) && !(tri)->used))
#define EDGEFREE2(edge) (((edge)->tri1 && !(edge)->tri1->used2) + ((edge)->tri2 && !(edge)->tri2->used2))
#define EDGEFREE(edge) (((edge)->tri1 && !(edge)->tri1->used) + ((edge)->tri2 && !(edge)->tri2->used))
// RenderWare's (not in the DWARF): one column for the whole test in the line tables
#define rwLLLinkAttached(link) ((link)->next)
#define RwMin(a, b) (((a) > (b)) ? (b) : (a))
#define RwMax(a, b) (((a) > (b)) ? (a) : (b))

static RpMeshopStatic MeshopStatic = {{0, 0, 0, 0, 0}, RpBuildMeshGenerateDefaultTriStrip, NULL};

static int SortPolygons(const void *pA, const void *pB)
{
    const RwUInt32 transBIT = 16;
    const RwUInt32 rastBIT = 8;
    const RwUInt32 pipeBIT = 4;
    const RwUInt32 texBIT = 2;
    const RwUInt32 matBIT = 1;
    const RpBuildMeshTriangle *const *mtpA = (const RpBuildMeshTriangle *const *)pA;
    const RpBuildMeshTriangle *const *mtpB = (const RpBuildMeshTriangle *const *)pB;
    RpMaterial *materialA = (*mtpA)->material;
    RpMaterial *materialB = (*mtpB)->material;
    RwRaster *rasterA;
    RwRaster *rasterB;
    RxPipeline *pipelineA;
    RxPipeline *pipelineB;
    RwTexture *textureA;
    RwTexture *textureB;
    RwUInt32 orderA;
    RwUInt32 orderB;

    if (materialA == materialB)
    {
        return 0;
    }

    orderA = 0;
    orderB = 0;

    if (materialA)
    {
        if (materialA->texture)
        {
            textureA = materialA->texture;
            rasterA = textureA->raster;
            switch (RwRasterGetFormat(rasterA) & rwRASTERFORMATPIXELFORMATMASK)
            {
            case rwRASTERFORMAT1555:
            case rwRASTERFORMAT4444:
            case rwRASTERFORMAT8888:
                orderA |= transBIT;
                break;
            }
        }
        else
        {
            textureA = NULL;
            rasterA = NULL;
        }

        if (materialA->color.alpha != 0xFF)
        {
            orderA |= transBIT;
        }

        pipelineA = materialA->pipeline;
    }
    else
    {
        textureA = NULL;
        rasterA = NULL;
        pipelineA = NULL;
    }

    if (materialB)
    {
        if (materialB->texture)
        {
            textureB = materialB->texture;
            rasterB = textureB->raster;
            switch (RwRasterGetFormat(rasterB) & rwRASTERFORMATPIXELFORMATMASK)
            {
            case rwRASTERFORMAT1555:
            case rwRASTERFORMAT4444:
            case rwRASTERFORMAT8888:
                orderB |= transBIT;
                break;
            }
        }
        else
        {
            textureB = NULL;
            rasterB = NULL;
        }

        if (materialB->color.alpha != 0xFF)
        {
            orderB |= transBIT;
        }

        pipelineB = materialB->pipeline;
    }
    else
    {
        textureB = NULL;
        rasterB = NULL;
        pipelineB = NULL;
    }

    orderA |= (materialA > materialB) ? matBIT : 0;
    orderB |= (materialA < materialB) ? matBIT : 0;
    orderA |= (rasterA > rasterB) ? rastBIT : 0;
    orderB |= (rasterA < rasterB) ? rastBIT : 0;
    orderA |= (pipelineA > pipelineB) ? pipeBIT : 0;
    orderB |= (pipelineA < pipelineB) ? pipeBIT : 0;
    orderA |= (textureA > textureB) ? texBIT : 0;
    orderB |= (textureA < textureB) ? texBIT : 0;

    return orderA - orderB;
}

static RpMesh *SortPolygonsInTriListMesh(RpMesh *mesh, RpMeshHeader *meshHeader __attribute__((unused)),
                                         void *pData __attribute__((unused)))
{
    RwUInt32 *vertexTagBuffer;
    RwUInt32 maxVertex, i, numTriangles;
    RxVertexIndex *indices;

    indices = mesh->indices;
    numTriangles = mesh->numIndices / 3;

    maxVertex = 0;
    for (i = 0; i < mesh->numIndices; i++)
    {
        maxVertex |= indices[i];
    }

    vertexTagBuffer = (RwUInt32 *)RwMalloc((maxVertex + 31) / 8, 0);
    if (vertexTagBuffer)
    {
        RxVertexIndex *oldIndices;
        RwUInt32 arraySize;

        arraySize = mesh->numIndices * sizeof(RxVertexIndex);
        oldIndices = (RxVertexIndex *)RwMalloc(arraySize, 0);
        if (oldIndices)
        {
            RwUInt32 outIndex;

            memcpy(oldIndices, indices, arraySize);

            outIndex = 0;
            while (outIndex < numTriangles)
            {
                RwUInt32 inIndex;

                {
                    RwUInt32 count = (maxVertex + 31) / 8;
                    char *cs = (char *)vertexTagBuffer;
                    char c = 0;

                    while (count--)
                    {
                        *cs++ = c;
                    }
                }

                for (inIndex = 0; inIndex < numTriangles; inIndex++)
                {
                    RxVertexIndex *testInds = &oldIndices[inIndex * 3];

                    if ((testInds[0] & testInds[1] & testInds[2]) != 0xFFFF &&
                        !(vertexTagBuffer[testInds[0] >> 5] & (1 << (testInds[0] & 31))) &&
                        !(vertexTagBuffer[testInds[1] >> 5] & (1 << (testInds[1] & 31))) &&
                        !(vertexTagBuffer[testInds[2] >> 5] & (1 << (testInds[2] & 31))))
                    {
                        vertexTagBuffer[testInds[0] >> 5] |= 1 << (testInds[0] & 31);
                        vertexTagBuffer[testInds[1] >> 5] |= 1 << (testInds[1] & 31);
                        vertexTagBuffer[testInds[2] >> 5] |= 1 << (testInds[2] & 31);

                        *indices++ = testInds[0];
                        *indices++ = testInds[1];
                        *indices++ = testInds[2];

                        testInds[0] = testInds[1] = testInds[2] = 0xFFFF;

                        outIndex++;
                    }
                }
            }

            RwFree(oldIndices);
        }

        RwFree(vertexTagBuffer);
    }

    return mesh;
}

static Edge *TriStripAddEdge(RwFreeList *edgeFreeList, Edge **edgelist, RwUInt16 v1, RwUInt16 v2, RwUInt32 tri,
                             TriBinEntry **binEntryArray)
{
    Edge *temp;
    Edge *newEdge;

    temp = *edgelist;
    while (temp)
    {
        if (temp->v2 == v1 && temp->v1 == v2 && !temp->tri2)
        {
            temp->tri1->adjCount++;
            binEntryArray[tri]->adjCount++;
            temp->tri2 = binEntryArray[tri];
            return temp;
        }
        temp = temp->next;
    }

    newEdge = (Edge *)RwFreeListAlloc(edgeFreeList, 0);
    newEdge->v1 = v1;
    newEdge->v2 = v2;
    newEdge->tri1 = binEntryArray[tri];
    newEdge->tri2 = NULL;
    newEdge->next = *edgelist;
    *edgelist = newEdge;

    return newEdge;
}

static TriBinEntry **TriStripBinEntryArrayDestroy(RwUInt32 numTris, MeshOpFreeLists *meshOpFreeLists, Edge *edge,
                                                  TriBinEntry **binEntryArray)
{
    RwUInt32 i;

    while (edge)
    {
        Edge *next = edge->next;

        RwFreeListFree(meshOpFreeLists->edgeFreeList, edge);
        edge = next;
    }
    RwFreeListDestroy(meshOpFreeLists->edgeFreeList);
    meshOpFreeLists->edgeFreeList = NULL;

    for (i = 0; i < numTris; i++)
    {
        RwFreeListFree(meshOpFreeLists->binEntryFreeList, binEntryArray[i]);
        binEntryArray[i] = NULL;
    }
    RwFreeListDestroy(meshOpFreeLists->binEntryFreeList);
    meshOpFreeLists->binEntryFreeList = NULL;
    RwFree(binEntryArray);

    return NULL;
}

static TriBinEntry **TriStripBinEntryArrayCreate(RwUInt32 numTris, MeshOpFreeLists *meshOpFreeLists, Edge **edgelist,
                                                 RpBuildMeshTriangle *triList)
{
    TriBinEntry **binEntryArray;
    RwUInt32 i;

    binEntryArray = (TriBinEntry **)RwMalloc(numTris * sizeof(TriBinEntry *), 0);
    meshOpFreeLists->binEntryFreeList = RwFreeListCreate(sizeof(TriBinEntry), numTris, 4);
    meshOpFreeLists->edgeFreeList = RwFreeListCreate(sizeof(Edge), numTris / 2 + 1, 4);

    for (i = 0; i < numTris; i++)
    {
        binEntryArray[i] = (TriBinEntry *)RwFreeListAlloc(meshOpFreeLists->binEntryFreeList, 0);
        binEntryArray[i]->adjCount = 0;
        binEntryArray[i]->tri = i;
        binEntryArray[i]->prev = NULL;
        binEntryArray[i]->next = NULL;
        binEntryArray[i]->used = FALSE;

        binEntryArray[i]->edge[0] = TriStripAddEdge(meshOpFreeLists->edgeFreeList, edgelist, triList[i].vertIndex[0],
                                                    triList[i].vertIndex[1], i, binEntryArray);
        binEntryArray[i]->edge[1] = TriStripAddEdge(meshOpFreeLists->edgeFreeList, edgelist, triList[i].vertIndex[1],
                                                    triList[i].vertIndex[2], i, binEntryArray);
        binEntryArray[i]->edge[2] = TriStripAddEdge(meshOpFreeLists->edgeFreeList, edgelist, triList[i].vertIndex[2],
                                                    triList[i].vertIndex[0], i, binEntryArray);
    }

    return binEntryArray;
}

static Edge *TriStripGetTriEdge(TriBinEntry *binEntry, RwUInt16 v1, RwUInt16 v2)
{
    if ((binEntry->edge[0]->v1 == v1 && binEntry->edge[0]->v2 == v2) ||
        (binEntry->edge[0]->v1 == v2 && binEntry->edge[0]->v2 == v1))
    {
        return binEntry->edge[0];
    }

    if ((binEntry->edge[1]->v1 == v1 && binEntry->edge[1]->v2 == v2) ||
        (binEntry->edge[1]->v1 == v2 && binEntry->edge[1]->v2 == v1))
    {
        return binEntry->edge[1];
    }

    if ((binEntry->edge[2]->v1 == v1 && binEntry->edge[2]->v2 == v2) ||
        (binEntry->edge[2]->v1 == v2 && binEntry->edge[2]->v2 == v1))
    {
        return binEntry->edge[2];
    }

    return NULL;
}

static void TriStripMarkTriUsed(TriBinEntry *tri, TriBinList *binListArray, RwInt32 currentAttempt)
{
    RwUInt8 i;
    TriBinEntry *newTri;

    if (currentAttempt <= 3)
    {
        tri->used2 = TRUE;
        return;
    }

    tri->used = TRUE;

    if (binListArray[tri->adjCount].head == tri)
    {
        binListArray[tri->adjCount].head = binListArray[tri->adjCount].head->next;
        if (binListArray[tri->adjCount].head)
        {
            binListArray[tri->adjCount].head->prev = NULL;
        }
    }
    else
    {
        if (tri->next)
        {
            tri->next->prev = tri->prev;
        }
        if (tri->prev)
        {
            tri->prev->next = tri->next;
        }
    }

    for (i = 0; i < 3; i++)
    {
        if (tri->edge[i]->tri1 && tri->edge[i]->tri1 != tri && !tri->edge[i]->tri1->used)
        {
            newTri = tri->edge[i]->tri1;
        }
        else if (tri->edge[i]->tri2 && !tri->edge[i]->tri2->used)
        {
            newTri = tri->edge[i]->tri2;
        }
        else
        {
            continue;
        }

        if (binListArray[newTri->adjCount].head == newTri)
        {
            binListArray[newTri->adjCount].head = binListArray[newTri->adjCount].head->next;
            if (binListArray[newTri->adjCount].head)
            {
                binListArray[newTri->adjCount].head->prev = NULL;
            }
        }
        else
        {
            if (newTri->next)
            {
                newTri->next->prev = newTri->prev;
            }
            if (newTri->prev)
            {
                newTri->prev->next = newTri->next;
            }
        }

        newTri->adjCount--;
        newTri->next = binListArray[newTri->adjCount].head;
        if (newTri->next)
        {
            newTri->next->prev = newTri;
        }
        binListArray[newTri->adjCount].head = newTri;
        newTri->prev = NULL;
    }
}

static RwUInt32 TriStripFollow(TriStripListEntry *strip, Edge *nextEdge, TriBinList *binListArray,
                               RpBuildMeshTriangle *triList, RwInt32 currentAttempt)
{
    RwUInt32 addedTris;
    Edge *prevEdge;
    Edge *otherEdge;
    RwBool nextIsLast;
    RwBool otherIsLast;
    RwBool turnResult;

    addedTris = 0;
    otherEdge = NULL;
    nextIsLast = FALSE;
    otherIsLast = FALSE;

    // FAKEMATCH: the nextIsLast test in the loop condition (and its reset on the turn path below) is unconfirmed:
    // it gives the not-last path's copy block the CFG edges the original's register coalescer order needs (see the
    // first comment), but the original's `if (nextIsLast)`/`if (!otherIsLast)` tests have line-0 rows, which this
    // shape doesn't reproduce either (#1068).
    while (!nextIsLast && nextEdge)
    {
        TriBinEntry *bestTri;
        RwUInt16 v1;
        RwUInt16 v2;
        RwUInt16 v3;

        if (strip->stripLen & 1)
        {
            v1 = strip->strip[strip->stripLen - 1];
            v2 = strip->strip[strip->stripLen - 2];
        }
        else
        {
            v1 = strip->strip[strip->stripLen - 2];
            v2 = strip->strip[strip->stripLen - 1];
        }

        bestTri = NULL;
        if (currentAttempt <= 3)
        {
            if (nextEdge->tri1 && !nextEdge->tri1->used2)
            {
                bestTri = nextEdge->tri1;
            }
            else if (nextEdge->tri2 && !nextEdge->tri2->used2)
            {
                bestTri = nextEdge->tri2;
            }
        }
        else
        {
            if (nextEdge->tri1 && !nextEdge->tri1->used)
            {
                bestTri = nextEdge->tri1;
            }
            else if (nextEdge->tri2 && !nextEdge->tri2->used)
            {
                bestTri = nextEdge->tri2;
            }
        }

        if (!bestTri)
        {
            break;
        }

        addedTris++;

        TriStripMarkTriUsed(bestTri, binListArray, currentAttempt);

        v3 = 0;
        if (triList[bestTri->tri].vertIndex[0] != v1 && triList[bestTri->tri].vertIndex[0] != v2)
        {
            v3 = triList[bestTri->tri].vertIndex[0];
        }
        if (triList[bestTri->tri].vertIndex[1] != v1 && triList[bestTri->tri].vertIndex[1] != v2)
        {
            v3 = triList[bestTri->tri].vertIndex[1];
        }
        if (triList[bestTri->tri].vertIndex[2] != v1 && triList[bestTri->tri].vertIndex[2] != v2)
        {
            v3 = triList[bestTri->tri].vertIndex[2];
        }

        prevEdge = nextEdge;
        nextEdge = TriStripGetTriEdge(bestTri, strip->strip[strip->stripLen - 1], v3);

        if (currentAttempt <= 3)
        {
            nextIsLast = !nextEdge || !EDGEFREE2(nextEdge);
        }
        else
        {
            nextIsLast = !nextEdge || !EDGEFREE(nextEdge);
        }

        if (nextIsLast)
        {
            turnResult = FALSE;

            if (bestTri->edge[0] != prevEdge && bestTri->edge[0] != nextEdge)
            {
                otherEdge = bestTri->edge[0];
            }
            else if (bestTri->edge[1] != prevEdge && bestTri->edge[1] != nextEdge)
            {
                otherEdge = bestTri->edge[1];
            }
            else if (bestTri->edge[2] != prevEdge && bestTri->edge[2] != nextEdge)
            {
                otherEdge = bestTri->edge[2];
            }

            if (currentAttempt <= 3)
            {
                otherIsLast = !otherEdge || !EDGEFREE2(otherEdge);
            }
            else
            {
                otherIsLast = !otherEdge || !EDGEFREE(otherEdge);
            }

            if (!otherIsLast)
            {
                if (strip->stripLen & 1)
                {
                    strip->strip[strip->stripLen] = v3;
                    strip->stripLen++;
                    return addedTris;
                }
                else
                {
                    turnResult = TRUE;
                    strip->strip[strip->stripLen] = strip->strip[strip->stripLen - 2];
                    strip->stripLen++;

                    strip->strip[strip->stripLen] = v3;
                    strip->stripLen++;
                    nextEdge = otherEdge;
                    nextIsLast = FALSE;  // FAKEMATCH: see the loop condition
                }
            }
            else
            {
                strip->strip[strip->stripLen] = v3;
                strip->stripLen++;
                return addedTris;
            }
        }
        else
        {
            strip->strip[strip->stripLen] = v3;
            strip->stripLen++;
        }
    }

    return addedTris;
}

static RwBool TriStripJoin(TriStripList *stripList, RwBool maintainWinding)
{
    RwUInt32 i, j;
    TriStripListEntry *newStrip;
    TriStripListEntry *stripPtr;
    TriStripListEntry *next;

    if (!stripList->head)
    {
        return FALSE;
    }

    newStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
    newStrip->stripLen = 0;
    newStrip->stripSize = 0;
    for (stripPtr = stripList->head; stripPtr; stripPtr = stripPtr->next)
    {
        newStrip->stripSize += stripPtr->stripLen + 6;
    }
    newStrip->strip = (RwUInt16 *)RwMalloc(newStrip->stripSize * sizeof(RwUInt32), 0);

    stripPtr = stripList->head;
    for (i = 0; i < stripPtr->stripLen; i++)
    {
        newStrip->strip[newStrip->stripLen] = stripPtr->strip[i];
        newStrip->stripLen++;
    }
    RwFree(stripPtr->strip);
    stripPtr->strip = NULL;
    next = stripPtr->next;
    RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), stripPtr);
    stripPtr = next;

    while (stripPtr)
    {
        TriStripListEntry *tempStrip;

        tempStrip = stripPtr;
        while (tempStrip)
        {
            if (newStrip->strip[newStrip->stripLen - 1] == tempStrip->strip[0])
            {
                j = 0;
                if ((newStrip->stripLen & 1) && maintainWinding)
                {
                    newStrip->strip[newStrip->stripLen] = newStrip->strip[newStrip->stripLen - 1];
                    j = 1;
                }
                break;
            }
            tempStrip = tempStrip->next;
        }

        if (!tempStrip)
        {
            tempStrip = stripPtr;
            while (tempStrip)
            {
                if (newStrip->strip[newStrip->stripLen - 2] == tempStrip->strip[0])
                {
                    if (!(newStrip->stripLen & 1) && maintainWinding)
                    {
                        newStrip->strip[newStrip->stripLen] = newStrip->strip[newStrip->stripLen - 2];
                        newStrip->strip[newStrip->stripLen + 1] = tempStrip->strip[0];
                        j = 2;
                    }
                    else
                    {
                        newStrip->strip[newStrip->stripLen] = newStrip->strip[newStrip->stripLen - 2];
                        j = 1;
                    }
                    break;
                }
                tempStrip = tempStrip->next;
            }
        }

        if (!tempStrip)
        {
            tempStrip = stripPtr;
            if ((newStrip->stripLen & 1) && maintainWinding)
            {
                newStrip->strip[newStrip->stripLen] = newStrip->strip[newStrip->stripLen - 1];
                newStrip->strip[newStrip->stripLen + 1] = tempStrip->strip[0];
                newStrip->strip[newStrip->stripLen + 2] = tempStrip->strip[0];
                j = 3;
            }
            else
            {
                newStrip->strip[newStrip->stripLen] = newStrip->strip[newStrip->stripLen - 1];
                newStrip->strip[newStrip->stripLen + 1] = tempStrip->strip[0];
                j = 2;
            }
        }

        newStrip->stripLen += j;
        for (i = 0; i < tempStrip->stripLen; i++)
        {
            newStrip->strip[newStrip->stripLen] = tempStrip->strip[i];
            newStrip->stripLen++;
        }
        RwFree(tempStrip->strip);
        tempStrip->strip = NULL;

        if (stripPtr == tempStrip)
        {
            next = stripPtr->next;
            RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), stripPtr);
            stripPtr = next;
        }
        else
        {
            TriStripListEntry *tempStrip2;

            for (tempStrip2 = stripPtr; tempStrip2->next != tempStrip; tempStrip2 = tempStrip2->next)
            {
            }
            tempStrip2->next = tempStrip->next;
            RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), tempStrip);
        }
    }

    stripList->head = newStrip;
    newStrip->next = NULL;

    return FALSE;
}

// RenderWare's (not in the DWARF): the number of unused triangles on an edge
#define EDGEAVAIL(e) (((e)->tri1 && !(e)->tri1->used) + ((e)->tri2 && !(e)->tri2->used))

static RwBool TriStripStripTris(RpBuildMeshTriangle *triList, RwUInt32 numTris, TriStripList *stripList,
                                RwBool preprocess)
{
    Edge *edgelist = NULL;
    TriStripListEntry *newStrip, *buildStrip, *revBuildStrip;
    RwUInt32 i, j;
    RwUInt32 trisUsed = 0;
    RwUInt32 trisUsedTemp = 0;
    TriBinList binListArray[4];
    TriBinEntry **binEntryArray;
    Edge *nextEdge = NULL;
    Edge *firstEdge = NULL;
    RwUInt32 offset, cacheOffset;
    MeshOpFreeLists meshOpFreeLists;
    RwInt32 bestOffset, currentAttempt;
    RwUInt32 bestSize = 0;
    RwBool testResult;

    binListArray[0].head = NULL;
    binListArray[1].head = NULL;
    binListArray[2].head = NULL;
    binListArray[3].head = NULL;

    meshOpFreeLists.binEntryFreeList = NULL;
    meshOpFreeLists.edgeFreeList = NULL;

    binEntryArray = TriStripBinEntryArrayCreate(numTris, &meshOpFreeLists, &edgelist, triList);

    for (i = 0; i < numTris; i++)
    {
        binEntryArray[i]->next = binListArray[binEntryArray[i]->adjCount].head;
        if (binEntryArray[i]->next)
        {
            binEntryArray[i]->next->prev = binEntryArray[i];
        }
        binListArray[binEntryArray[i]->adjCount].head = binEntryArray[i];
        binEntryArray[i]->prev = NULL;
    }

    buildStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
    buildStrip->stripSize = (numTris * 2) + 2;
    buildStrip->stripLen = 0;
    buildStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * buildStrip->stripSize, 0);

    revBuildStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
    revBuildStrip->stripSize = (numTris * 2) + 2;
    revBuildStrip->stripLen = 0;
    revBuildStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * revBuildStrip->stripSize, 0);

    bestOffset = 0;
    while (trisUsed < numTris)
    {
        if (binListArray[0].head)
        {
            RwUInt32 tri = binListArray[0].head->tri;

            newStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
            newStrip->next = stripList->head;
            stripList->head = newStrip;
            newStrip->stripSize = 3;
            newStrip->stripLen = 3;
            newStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * 3, 0);
            newStrip->strip[0] = triList[tri].vertIndex[0];
            newStrip->strip[1] = triList[tri].vertIndex[1];
            newStrip->strip[2] = triList[tri].vertIndex[2];
            binListArray[0].head->used = TRUE;
            binListArray[0].head->used2 = TRUE;
            binListArray[0].head = binListArray[0].head->next;
            if (binListArray[0].head)
            {
                binListArray[0].head->prev = NULL;
            }
            trisUsed++;
        }
        else
        {
            RpBuildMeshTriangle *source;

            i = 1;
            while (!binListArray[i].head)
            {
                i++;
            }

            if (EDGEAVAIL(binListArray[i].head->edge[2]) > 1 && EDGEAVAIL(binListArray[i].head->edge[1]) > 1)
            {
                bestOffset = 1;
            }
            else if (EDGEAVAIL(binListArray[i].head->edge[0]) > 1 && EDGEAVAIL(binListArray[i].head->edge[2]) > 1)
            {
                bestOffset = 2;
            }
            else if (EDGEAVAIL(binListArray[i].head->edge[1]) > 1 && EDGEAVAIL(binListArray[i].head->edge[0]) > 1)
            {
                bestOffset = 0;
            }
            else
            {
                if (EDGEAVAIL(binListArray[i].head->edge[0]) > EDGEAVAIL(binListArray[i].head->edge[1]))
                {
                    if (EDGEAVAIL(binListArray[i].head->edge[0]) > EDGEAVAIL(binListArray[i].head->edge[2]))
                    {
                        bestOffset = 2;
                    }
                    else
                    {
                        bestOffset = 1;
                    }
                }
                else
                {
                    if (EDGEAVAIL(binListArray[i].head->edge[1]) > EDGEAVAIL(binListArray[i].head->edge[2]))
                    {
                        bestOffset = 0;
                    }
                    else
                    {
                        bestOffset = 1;
                    }
                }
            }

            cacheOffset = bestOffset;
            bestSize = 0;
            trisUsedTemp = trisUsed;
            if (preprocess)
            {
                currentAttempt = 0;
            }
            else
            {
                currentAttempt = 3;
            }
        nextAttempt:
            trisUsed = trisUsedTemp;
            for (j = 0; j < numTris; j++)
            {
                binEntryArray[j]->used2 = binEntryArray[j]->used;
            }

            switch (currentAttempt++)
            {
            case 0:
                offset = cacheOffset;
                break;
            case 1:
                offset = (cacheOffset + 1) % 3;
                break;
            case 2:
                offset = (cacheOffset + 2) % 3;
                break;
            default:
                offset = bestOffset;
                break;
            }

            switch (offset)
            {
            case 0:
                nextEdge = binListArray[i].head->edge[1];
                firstEdge = binListArray[i].head->edge[0];
                break;
            case 1:
                nextEdge = binListArray[i].head->edge[2];
                firstEdge = binListArray[i].head->edge[1];
                break;
            case 2:
                nextEdge = binListArray[i].head->edge[0];
                firstEdge = binListArray[i].head->edge[2];
                break;
            }

            source = &triList[binListArray[i].head->tri];

            buildStrip->strip[0] = source->vertIndex[(0 + offset) % 3];
            buildStrip->strip[1] = source->vertIndex[(1 + offset) % 3];
            buildStrip->strip[2] = source->vertIndex[(2 + offset) % 3];
            buildStrip->stripLen = 3;

            TriStripMarkTriUsed(binListArray[i].head, binListArray, currentAttempt);
            trisUsed++;

            trisUsed += TriStripFollow(buildStrip, nextEdge, binListArray, triList, currentAttempt);

            if (currentAttempt <= 3)
            {
                testResult = EDGEFREE2(firstEdge);
            }
            else
            {
                testResult = EDGEFREE(firstEdge);
            }
            if (testResult)
            {
                revBuildStrip->strip[0] = buildStrip->strip[1];
                revBuildStrip->strip[1] = buildStrip->strip[0];
                revBuildStrip->stripLen = 2;
                trisUsed += TriStripFollow(revBuildStrip, firstEdge, binListArray, triList, currentAttempt);

                if (revBuildStrip->stripLen & 1)
                {
                    revBuildStrip->strip[revBuildStrip->stripLen] = revBuildStrip->strip[revBuildStrip->stripLen - 2];
                    revBuildStrip->stripLen++;
                }

                if (trisUsed > bestSize)
                {
                    bestSize = trisUsed;
                    bestOffset = offset;
                }

                if (currentAttempt < 4)
                {
                    goto nextAttempt;
                }

                newStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
                newStrip->next = stripList->head;
                stripList->head = newStrip;
                newStrip->stripSize = buildStrip->stripLen + revBuildStrip->stripLen - 2;
                newStrip->stripLen = 0;
                newStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * newStrip->stripSize, 0);
                while (revBuildStrip->stripLen > 2)
                {
                    newStrip->strip[newStrip->stripLen] = revBuildStrip->strip[revBuildStrip->stripLen - 1];
                    newStrip->stripLen++;
                    revBuildStrip->stripLen--;
                }
                memcpy(&newStrip->strip[newStrip->stripLen], buildStrip->strip,
                       sizeof(RwUInt32) * buildStrip->stripLen);
                newStrip->stripLen = newStrip->stripSize;
            }
            else
            {
                if (trisUsed > bestSize)
                {
                    bestSize = trisUsed;
                    bestOffset = offset;
                }

                if (currentAttempt < 4)
                {
                    goto nextAttempt;
                }

                newStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
                newStrip->next = stripList->head;
                stripList->head = newStrip;
                newStrip->stripSize = buildStrip->stripLen;
                newStrip->stripLen = buildStrip->stripLen;
                newStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * buildStrip->stripLen, 0);
                memcpy(newStrip->strip, buildStrip->strip, buildStrip->stripLen * sizeof(RwUInt32));
            }
        }
    }

    RwFree(revBuildStrip->strip);
    revBuildStrip->strip = NULL;
    RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), revBuildStrip);
    RwFree(buildStrip->strip);
    buildStrip->strip = NULL;
    RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), buildStrip);

    TriStripBinEntryArrayDestroy(numTris, &meshOpFreeLists, edgelist, binEntryArray);

    return TRUE;
}

static RpMeshHeader *TriStripMeshGenerate(RpBuildMesh *mesh, RwBool preprocess, RwBool maintainWinding)
{
    RpMeshHeader *result;
    RpBuildMeshTriangle **triPointers;
    RpMesh *meshEl;
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 numMats;
    RwUInt32 meshSize;
    RwUInt32 triPointerIndex;
    RpBuildMeshTriangle **tempTriPtr;
    RpBuildMeshTriangle *triList;
    TriStripList stripList;
    TriStripListEntry *stripPtr;
    RwUInt16 numOutMeshes = 0;
    RwUInt16 numAllocatedOutMeshes = 0;
    RxVertexIndex *stripMeshInds;
    RpMesh **outMeshes;
    RpMesh *outMeshInfo = NULL;
    RwUInt32 totalIndices;

    triPointers = (RpBuildMeshTriangle **)RwMalloc(sizeof(RpBuildMeshTriangle *) * mesh->numTriangles, 0);
    if (!triPointers)
    {
        return NULL;
    }

    for (i = 0; i < mesh->numTriangles; i++)
    {
        triPointers[i] = &(mesh->meshTriangles[i]);
    }

    qsort(triPointers, mesh->numTriangles, sizeof(RpBuildMeshTriangle *), SortPolygons);

    numMats = 1;
    if (mesh->numTriangles > 1)
    {
        RpMaterial *lastMat = triPointers[0]->material;

        for (i = 1; i < mesh->numTriangles; i++)
        {
            if (triPointers[i]->material != lastMat)
            {
                numMats++;
                lastMat = triPointers[i]->material;
            }
        }
    }

    outMeshes = (RpMesh **)RwMalloc(sizeof(RpMesh *) * numMats, 0);
    outMeshInfo = (RpMesh *)RwMalloc(sizeof(RpMesh) * numMats, 0);

    numMats = 1;
    outMeshInfo[0].material = triPointers[0]->material;
    outMeshInfo[0].numIndices = 0;
    outMeshInfo[0].indices = NULL;
    if (mesh->numTriangles > 1)
    {
        for (i = 0; i < mesh->numTriangles - 1; i++)
        {
            if (triPointers[i]->material != triPointers[i + 1]->material)
            {
                outMeshInfo[numMats].material = triPointers[i + 1]->material;
                outMeshInfo[numMats].numIndices = i + 1;
                outMeshInfo[numMats].indices = NULL;
                outMeshInfo[numMats - 1].numIndices = (i + 1) - outMeshInfo[numMats - 1].numIndices;
                numMats++;
            }
        }
    }
    outMeshInfo[numMats - 1].numIndices = mesh->numTriangles - outMeshInfo[numMats - 1].numIndices;

    RWMESHGLOBAL(triStripListEntryFreeList) =
        RwFreeListCreate(sizeof(TriStripListEntry), (mesh->numTriangles / 10) + 5, 4);

    tempTriPtr = triPointers;
    triPointerIndex = 0;
    stripList.head = NULL;
    for (i = 0; i < numMats; i++)
    {
        triList = (RpBuildMeshTriangle *)RwMalloc(sizeof(RpBuildMeshTriangle) * outMeshInfo[i].numIndices, 0);
        for (j = 0; j < outMeshInfo[i].numIndices; j++)
        {
            triList[j] = **tempTriPtr++;
        }

        TriStripStripTris(triList, outMeshInfo[i].numIndices, &stripList, preprocess);
        TriStripJoin(&stripList, maintainWinding);

        stripPtr = stripList.head;
        while (stripPtr)
        {
            RwUInt32 bytes;

            bytes = sizeof(RpMesh) + (stripPtr->stripLen * sizeof(RxVertexIndex));
            meshEl = (RpMesh *)RwMalloc(bytes, 0);
            meshEl->material = outMeshInfo[i].material;
            meshEl->numIndices = stripPtr->stripLen;
            meshEl->indices = (RxVertexIndex *)(meshEl + 1);
            for (j = 0; j < meshEl->numIndices; j++)
            {
                meshEl->indices[j] = stripPtr->strip[j];
            }

            outMeshes[numOutMeshes] = meshEl;
            numOutMeshes++;
            stripPtr = stripPtr->next;
        }

        while (NULL != stripList.head)
        {
            stripPtr = stripList.head;
            stripList.head = stripPtr->next;
            RwFree(stripPtr->strip);
            stripPtr->strip = NULL;
            RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), stripPtr);
        }

        RwFree(triList);
        triList = NULL;
    }

    RwFreeListDestroy(RWMESHGLOBAL(triStripListEntryFreeList));
    RWMESHGLOBAL(triStripListEntryFreeList) = NULL;

    meshSize = sizeof(RpMeshHeader);
    totalIndices = 0;
    for (i = 0; i < numOutMeshes; i++)
    {
        RwUInt32 indexSize;

        indexSize = sizeof(RxVertexIndex) * outMeshes[i]->numIndices;
        meshSize += sizeof(RpMesh) + indexSize;
        totalIndices += outMeshes[i]->numIndices;
    }

    result = _rpMeshHeaderCreate(meshSize);
    result->flags = rpMESHHEADERTRISTRIP;
    result->numMeshes = numOutMeshes;
    result->serialNum = RWMESHGLOBAL(nextSerialNum);
    result->firstMeshOffset = 0;
    result->totalIndicesInMesh = totalIndices;
    RWMESHGLOBAL(nextSerialNum)++;

    meshEl = (RpMesh *)(result + 1);
    stripMeshInds = (RxVertexIndex *)(meshEl + numOutMeshes);
    for (i = 0; i < numOutMeshes; i++)
    {
        meshEl->indices = stripMeshInds;
        meshEl->numIndices = outMeshes[i]->numIndices;
        meshEl->material = outMeshes[i]->material;
        meshSize = (sizeof(RxVertexIndex) * outMeshes[i]->numIndices);
        memcpy(stripMeshInds, outMeshes[i]->indices, meshSize);
        stripMeshInds += meshEl->numIndices;
        RwFree(outMeshes[i]);
        outMeshes[i] = NULL;
        meshEl++;
    }

    RwFree(triPointers);
    triPointers = NULL;

    RwFree(outMeshes);
    outMeshes = NULL;

    RwFree(outMeshInfo);
    outMeshInfo = NULL;

    return result;
}

static RwBool _rpTriStripPolygonSharedVertex4(RpTriStripPolygon *poly1, RpTriStripPolygon *poly2,
                                              RpTriStripPolygon *poly3, RpTriStripPolygon *poly4)
{
    RwUInt32 i, j, k, l;

    for (i = 0; i < poly1->numEdges; i++)
    {
        for (j = 0; j < poly2->numEdges; j++)
        {
            if (poly1->vertIndex[i] == poly2->vertIndex[j])
            {
                break;
            }
        }

        if (j < poly2->numEdges)
        {
            for (k = 0; k < poly3->numEdges; k++)
            {
                if (poly1->vertIndex[i] == poly3->vertIndex[k])
                {
                    break;
                }
            }

            if (k < poly3->numEdges)
            {
                for (l = 0; l < poly4->numEdges; l++)
                {
                    if (poly1->vertIndex[i] == poly4->vertIndex[l])
                    {
                        break;
                    }
                }

                /* The original tests l against poly3's edge count (RenderWare's bug, kept) */
                if (l < poly3->numEdges)
                {
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

static RxVertexIndex _rpTriStripPolygonSharedVertex3(RpTriStripPolygon *polygon1, RpTriStripPolygon *polygon2,
                                                     RpTriStripPolygon *polygon3)
{
    RwUInt32 i, j, k;

    for (i = 0; i < polygon1->numEdges; i++)
    {
        for (j = 0; j < polygon2->numEdges; j++)
        {
            if (polygon1->vertIndex[i] == polygon2->vertIndex[j])
            {
                for (k = 0; k < polygon3->numEdges; k++)
                {
                    if (polygon1->vertIndex[i] == polygon3->vertIndex[k])
                    {
                        goto found;
                    }
                }
            }
        }
    }

found:
    return polygon1->vertIndex[i];
}

static RxVertexIndex _rpTriStripPolygonSharedVertex2(RpTriStripPolygon *polygon1, RpTriStripPolygon *polygon2)
{
    RwUInt32 i, j;

    for (i = 0; i < polygon1->numEdges; i++)
    {
        for (j = 0; j < polygon2->numEdges; j++)
        {
            if (polygon1->vertIndex[i] == polygon2->vertIndex[j])
            {
                goto found;
            }
        }
    }

found:
    return polygon1->vertIndex[i];
}

static RxVertexIndex _rpTriStripPolygonOtherSharedVertex2(RpTriStripPolygon *polygon1, RpTriStripPolygon *polygon2,
                                                          RxVertexIndex index)
{
    RwUInt32 i, j;

    for (i = 0; i < polygon1->numEdges; i++)
    {
        if (polygon1->vertIndex[i] != index)
        {
            for (j = 0; j < polygon2->numEdges; j++)
            {
                if (polygon1->vertIndex[i] == polygon2->vertIndex[j])
                {
                    goto found;
                }
            }
        }
    }

found:
    return polygon1->vertIndex[i];
}

static RxVertexIndex _rpTriStripPolygonOtherVertex(RpTriStripPolygon *polygon, RxVertexIndex index1,
                                                   RxVertexIndex index2)
{
    RwUInt32 i;

    for (i = 0; i < polygon->numEdges; i++)
    {
        if (polygon->vertIndex[i] != index1 && polygon->vertIndex[i] != index2)
        {
            break;
        }
    }

    return polygon->vertIndex[i];
}

static void _rpTriStripTunnelEdges(RpTriStripTunnel *tunnel)
{
    RwUInt32 i;

    for (i = 0; i < tunnel->length; i++)
    {
        tunnel->edges[i]->strip = !tunnel->edges[i]->strip;
    }
}

static RwUInt32 _rpTriStripPolygonNumStripEdges(RpTriStripPolygon *polygon)
{
    RwUInt32 i;
    RwUInt32 numStripEdges = 0;

    for (i = 0; i < polygon->numEdges; i++)
    {
        if (polygon->edges[i]->strip)
        {
            numStripEdges++;
        }
    }

    return numStripEdges;
}

static void _rpTriStripMeshComplementTunnel(RpTriStripMesh *mesh, RpTriStripTunnel *tunnel)
{
    RwUInt32 i;
    RpTriStripPolygon *polygon;
    RwUInt32 numStripEdges;

    _rpTriStripTunnelEdges(tunnel);

    for (i = 0; i <= tunnel->length; i++)
    {
        polygon = tunnel->polygons[i];
        numStripEdges = _rpTriStripPolygonNumStripEdges(polygon);

        if (polygon->inEndLink.next)
        {
            if (numStripEdges >= 2)
            {
                rwLinkListRemoveLLLink(&polygon->inEndLink);
                rwLLLinkInitialize(&polygon->inEndLink);
            }
        }
        else if (numStripEdges <= 1)
        {
            rwLinkListAddLLLink(&mesh->polygonEndList, &polygon->inEndLink);
        }
    }
}

static RwBool _rpTriStripTunnelCheckStrips(RpTriStripTunnel *tunnel)
{
    RpTriStripPolygon *curr, *polygon, *next, *temp;
    RwUInt32 i;

    for (i = 0; i < tunnel->length; i += 2)
    {
        polygon = tunnel->polygons[i];
        curr = tunnel->polygons[i | 1];
        next = RpTriStripPolygonFollowStrip(curr, polygon);

        while (next && polygon != next)
        {
            temp = RpTriStripPolygonFollowStrip(next, curr);
            curr = next;
            next = temp;
        }

        if (next)
        {
            return FALSE;
        }
    }

    return TRUE;
}

static RwUInt32 _rpTriStripTunnelCost(RpTriStripTunnel *tunnel, RpTriStripTunnelData *tunnelData)
{
    static RwUInt32 testFrame = 1;
    RwUInt32 i;
    RwUInt32 cost;
    RpTriStripPolygon *polygon, *next, *next2;

    cost = 0;
    for (i = 0; i <= tunnel->length; i++)
    {
        polygon = tunnel->polygons[i];
        if (testFrame != polygon->testFrame)
        {
            next = RpTriStripPolygonFollowStrip(polygon, NULL);
            while (next)
            {
                next2 = RpTriStripPolygonFollowStrip(next, polygon);
                polygon = next;
                next = next2;
            }

            cost += tunnelData->costCB(polygon, testFrame, tunnelData->data);
        }
    }

    testFrame++;

    return cost;
}

static RwBool _rpTriStripTunnelValid(RpTriStripTunnel *tunnel, RpTriStripTunnelData *tunnelData)
{
    RwBool result;

    if ((tunnel->length & 1) && !tunnel->polygons[tunnel->length]->inEndLink.next)
    {
        return FALSE;
    }

    _rpTriStripTunnelEdges(tunnel);
    result = _rpTriStripTunnelCheckStrips(tunnel);

    if (!result || tunnel->length < 2)
    {
        _rpTriStripTunnelEdges(tunnel);
    }
    else
    {
        RwUInt32 oldCost, newCost;

        newCost = _rpTriStripTunnelCost(tunnel, tunnelData);
        _rpTriStripTunnelEdges(tunnel);
        oldCost = _rpTriStripTunnelCost(tunnel, tunnelData);

        result = oldCost > newCost;
    }

    return result;
}

static RwBool _rpTriStripTunnelFind(RpTriStripTunnel *tunnel, RpTriStripTunnelData *tunnelData,
                                    _rpTriStripTunnelStack *stack)
{
    RwUInt32 i;
    RpTriStripEdge *edge;
    RpTriStripPolygon *polygon;
    _rpTriStripTunnelStack *top;
    RwUInt32 j;
    RwBool strip;

    top = stack;
    for (i = 0; i < tunnel->polygons[0]->numEdges; i++)
    {
        edge = tunnel->polygons[0]->edges[i];

        if (!edge->strip)
        {
            polygon = tunnel->polygons[0] == edge->poly1 ? edge->poly2 : edge->poly1;

            if (polygon)
            {
                top->edge = edge;
                top->polygon = polygon;
                top->length = 1;
                top++;
            }
        }
    }

    while (top > stack)
    {
        top--;

        tunnel->length = top->length;
        tunnel->edges[tunnel->length - 1] = top->edge;
        tunnel->polygons[tunnel->length] = top->polygon;
        strip = tunnel->length & 1;

        if (_rpTriStripTunnelValid(tunnel, tunnelData))
        {
            return TRUE;
        }

        if (tunnel->length < tunnel->maxLength)
        {
            polygon = tunnel->polygons[tunnel->length];
            for (i = 0; i < polygon->numEdges; i++)
            {
                edge = polygon->edges[i];

                if (strip == edge->strip && edge != tunnel->edges[tunnel->length - 1])
                {
                    top->polygon = polygon == edge->poly1 ? edge->poly2 : edge->poly1;

                    if (top->polygon)
                    {
                        for (j = 0; j <= tunnel->length; j++)
                        {
                            if (top->polygon == tunnel->polygons[j])
                            {
                                break;
                            }
                        }

                        if (j > tunnel->length)
                        {
                            top->length = tunnel->length + 1;
                            top->edge = edge;
                            top++;
                        }
                    }
                }
            }
        }
    }

    return FALSE;
}

static RwBool _rpTriStripPolygonWindingCorrect(RpTriStripPolygon *polygon, RxVertexIndex index1, RxVertexIndex index2,
                                               RwUInt32 winding)
{
    RwUInt32 i;

    for (i = 0; i < polygon->numEdges; i++)
    {
        if (index1 == polygon->vertIndex[i])
        {
            break;
        }
    }

    if (index2 == polygon->vertIndex[(i + 1) % polygon->numEdges])
    {
        return (winding == 1);
    }

    return (winding == 2);
}

static RwBool _rpTriStripPolygonStripIndex(RpTriStripPolygon *polygon, RxVertexIndex index1, RxVertexIndex index2,
                                           RxVertexIndex index3, RxVertexIndex *index)
{
    RwUInt32 i;
    RwBool tristrip = FALSE;

    *index = index1;
    for (i = 0; i < polygon->numEdges; i++)
    {
        if (index1 == polygon->vertIndex[i] || index2 == polygon->vertIndex[i] || index3 == polygon->vertIndex[i])
        {
            if (index2 == polygon->vertIndex[i])
            {
                tristrip = TRUE;
            }
        }
        else
        {
            *index = polygon->vertIndex[i];
        }
    }

    return tristrip;
}

static RwUInt32 _rpTriStripPolygonSharedVertices(RpTriStripPolygon *polygon1, RpTriStripPolygon *polygon2)
{
    RwUInt32 numShared = 0;
    RwUInt32 i, j;

    for (i = 0; i < polygon1->numEdges; i++)
    {
        for (j = 0; j < polygon2->numEdges; j++)
        {
            if (polygon1->vertIndex[i] == polygon2->vertIndex[j])
            {
                numShared++;
                break;
            }
        }
    }

    return numShared;
}

static RwUInt32 _rpTriStripPolygonAdjCount(RpTriStripPolygon *polygon)
{
    RwUInt32 i;
    RwUInt32 adj = 0;

    for (i = 0; i < polygon->numEdges; i++)
    {
        RpTriStripEdge *edge = polygon->edges[i];

        if ((edge->poly1 && edge->poly1 != polygon && edge->poly1->inFreeLink.next) ||
            (edge->poly2 && edge->poly2 != polygon && edge->poly2->inFreeLink.next))
        {
            adj++;
        }
    }

    return adj;
}

static RpTriStripEdge *_rpTriStripEdgeFindNext(RpTriStripEdge *edge, RpTriStripPolygon *polygon,
                                               RxVertexIndex otherIndex, RwUInt32 testFrame)
{
    RwUInt32 i;
    RpTriStripEdge *testEdge;
    RpTriStripPolygon *testPolygon;

    for (i = 0; i < 3; i++)
    {
        testEdge = polygon->edges[i];
        if (testEdge != edge && testEdge->vert1 != otherIndex && testEdge->vert2 != otherIndex)
        {
            testPolygon = testEdge->poly1 == polygon ? testEdge->poly2 : testEdge->poly1;
            if (testPolygon && testPolygon->testFrame != testFrame && testPolygon->inFreeLink.next)
            {
                return testEdge;
            }
        }
    }

    for (i = 0; i < 3; i++)
    {
        testEdge = polygon->edges[i];
        if (testEdge != edge)
        {
            testPolygon = testEdge->poly1 == polygon ? testEdge->poly2 : testEdge->poly1;
            if (testPolygon && testPolygon->testFrame != testFrame && testPolygon->inFreeLink.next)
            {
                return testEdge;
            }
        }
    }

    return NULL;
}

static RpTriStripMesh *_rpTriStripMeshCreate(RpBuildMeshTriangle **triangles, RwUInt32 numTriangles)
{
    RwUInt32 i, j;
    RpTriStripMesh *mesh;
    RpTriStripEdge *edge, *testEdge;
    RpTriStripPolygon *poly;
    _rpTriStripVertex *vertices;
    _rpTriStripEdge *edges, *nextEdge;
    RwUInt32 numVertices;

    numVertices = 0;
    for (i = 0; i < numTriangles; i++)
    {
        for (j = 0; j < 3; j++)
        {
            if (numVertices < triangles[i]->vertIndex[j])
            {
                numVertices = triangles[i]->vertIndex[j];
            }
        }
    }

    vertices = (_rpTriStripVertex *)RwMalloc(numVertices * sizeof(_rpTriStripVertex), 0);
    for (i = 0; i < numVertices; i++)
    {
        rwLinkListInitialize(&vertices[i].triangleList);
    }

    edges = (_rpTriStripEdge *)RwMalloc(numTriangles * 3 * sizeof(_rpTriStripEdge), 0);

    mesh = (RpTriStripMesh *)RwMalloc(
        sizeof(RpTriStripMesh) + numTriangles * (sizeof(RpTriStripPolygon) + 3 * sizeof(RpTriStripEdge)), 0);
    mesh->numPolygons = numTriangles;
    rwLinkListInitialize(&mesh->polygonEndList);
    rwLinkListInitialize(&mesh->polygonFreeList);
    rwLinkListInitialize(&mesh->polygonUsedList);
    rwLinkListInitialize(&mesh->edgeFreeList);
    rwLinkListInitialize(&mesh->edgeUsedList);

    poly = (RpTriStripPolygon *)(mesh + 1);
    edge = (RpTriStripEdge *)(poly + numTriangles);
    nextEdge = edges;

    for (i = 0; i < numTriangles; i++)
    {
        poly->vertIndex[0] = triangles[i]->vertIndex[0];
        poly->vertIndex[1] = triangles[i]->vertIndex[1];
        poly->vertIndex[2] = triangles[i]->vertIndex[2];

        /* Bitwise &: one branch in the IR (50%), which gives the edge search the original's frequency */
        if ((poly->vertIndex[0] != poly->vertIndex[1]) & (poly->vertIndex[1] != poly->vertIndex[2]) &
            (poly->vertIndex[2] != poly->vertIndex[0]))
        {
            rwLinkListAddLLLink(&mesh->polygonUsedList, &poly->inUsedLink);
            rwLinkListAddLLLink(&mesh->polygonEndList, &poly->inEndLink);
            poly->numEdges = 3;
            poly->testFrame = 0;

            for (j = 0; j < 3; j++)
            {
                RxVertexIndex index1, index2;
                _rpTriStripVertex *vertex;
                RwLLLink *curr, *end;

                index1 = poly->vertIndex[j];
                index2 = poly->vertIndex[(j + 1) % 3];
                if (index1 > index2)
                {
                    index1 ^= index2;
                    index2 ^= index1;
                    index1 ^= index2;
                }
                vertex = &vertices[index1];

                curr = rwLinkListGetFirstLLLink(&vertex->triangleList);
                end = rwLinkListGetTerminator(&vertex->triangleList);
                while (curr != end)
                {
                    testEdge = rwLLLinkGetData(curr, _rpTriStripEdge, inVertexLink)->edge;
                    if (index2 == testEdge->vert2 && NULL == testEdge->poly2 &&
                        2 == _rpTriStripPolygonSharedVertices(poly, testEdge->poly1))
                    {
                        break;
                    }
                    curr = rwLLLinkGetNext(curr);
                }

                if (curr != end)
                {
                    poly->edges[j] = testEdge;
                    testEdge->poly2 = poly;
                }
                else
                {
                    rwLinkListAddLLLink(&mesh->edgeUsedList, &edge->inUsedLink);
                    poly->edges[j] = edge;
                    edge->poly1 = poly;
                    edge->poly2 = NULL;
                    edge->vert1 = index1;
                    edge->vert2 = index2;
                    edge->strip = FALSE;

                    nextEdge->edge = edge;
                    rwLinkListAddLLLink(&vertex->triangleList, &nextEdge->inVertexLink);
                    nextEdge++;
                    edge++;
                }
            }

            poly++;
        }
    }

    RwFree(edges);
    RwFree(vertices);

    return mesh;
}

static void _rpTriStripGetStrip(RwLLLink *link, RpTriStripPolygon **polygon1, RpTriStripPolygon **polygon2,
                                RpTriStripPolygon **polygon3, RxVertexIndex *index1, RxVertexIndex *index2,
                                RxVertexIndex *index3)
{
    *polygon1 = rwLLLinkGetData(link, RpTriStripPolygon, inEndLink);
    *polygon2 = RpTriStripPolygonFollowStrip(*polygon1, NULL);
    if (!*polygon2)
    {
        *index1 = (*polygon1)->vertIndex[0];
        *index2 = (*polygon1)->vertIndex[1];
        *index3 = (*polygon1)->vertIndex[2];
        *polygon3 = NULL;
    }
    else
    {
        *polygon3 = RpTriStripPolygonFollowStrip(*polygon2, *polygon1);
        if (!*polygon3)
        {
            *index3 = _rpTriStripPolygonSharedVertex2(*polygon1, *polygon2);
        }
        else
        {
            *index3 = _rpTriStripPolygonSharedVertex3(*polygon1, *polygon2, *polygon3);
        }

        *index2 = _rpTriStripPolygonOtherSharedVertex2(*polygon1, *polygon2, *index3);

        *index1 = _rpTriStripPolygonOtherVertex(*polygon1, *index2, *index3);
    }
}

static void _rpTriStripMeshCreateOutput(RpTriStripMesh *inMesh, RpMesh *outMesh, RpTriStripData *data)
{
    RwLLLink *curr, *end;
    RpTriStripPolygon *polygon1 = NULL, *polygon2 = NULL, *polygon3 = NULL;
    RwUInt32 winding;
    RxVertexIndex *indices;
    RxVertexIndex index1, index2, index3;
    RxVertexIndex index, testIndex;

    winding = data->ignoreWinding ? 0 : 1;
    indices = outMesh->indices;
    curr = end = rwLinkListGetTerminator(&inMesh->polygonEndList);

    for (;;)
    {
        if (curr == end)
        {
            for (curr = rwLinkListGetFirstLLLink(&inMesh->polygonEndList); curr != end; curr = rwLLLinkGetNext(curr))
            {
                _rpTriStripGetStrip(curr, &polygon1, &polygon2, &polygon3, &index1, &index2, &index3);
                if (!winding || _rpTriStripPolygonWindingCorrect(polygon1, index1, index2, winding))
                {
                    if (winding)
                    {
                        winding ^= 3;
                    }

                    if (indices != outMesh->indices)
                    {
                        *indices = indices[-1];
                        indices++;
                        *indices++ = index1;
                    }

                    break;
                }
            }
        }

        if (curr == end)
        {
            curr = rwLinkListGetFirstLLLink(&inMesh->polygonEndList);
            if (curr == end)
            {
                break;
            }

            _rpTriStripGetStrip(curr, &polygon1, &polygon2, &polygon3, &index1, &index2, &index3);
            if (indices != outMesh->indices)
            {
                *indices = indices[-1];
                indices++;
                *indices++ = index1;
            }
            *indices++ = index1;
        }

        *indices++ = index1;
        *indices++ = index2;
        *indices++ = index3;

        while (NULL != polygon2)
        {
            polygon1 = polygon2;
            polygon2 = polygon3;
            polygon3 = polygon2 ? RpTriStripPolygonFollowStrip(polygon2, polygon1) : NULL;

            if (polygon1->inEndLink.next)
            {
                rwLinkListRemoveLLLink(&polygon1->inEndLink);
                rwLLLinkInitialize(&polygon1->inEndLink);
            }

            if (_rpTriStripPolygonStripIndex(polygon1, indices[-3], indices[-2], indices[-1], &index))
            {
                if (winding)
                {
                    if (_rpTriStripPolygonWindingCorrect(polygon1, indices[-2], indices[-1], winding))
                    {
                        winding ^= 3;
                    }
                    else
                    {
                        *indices = indices[-2];
                        indices++;
                        *indices = indices[-1];
                        indices++;
                        *indices = indices[-3];
                        indices++;
                    }
                }
                *indices++ = index;
            }
            else if (NULL == polygon2 ||
                     _rpTriStripPolygonStripIndex(polygon2, indices[-3], indices[-1], index, &testIndex))
            {
                indices[0] = indices[-1];
                indices[-1] = indices[-3];
                indices++;
                if (winding)
                {
                    if (!_rpTriStripPolygonWindingCorrect(polygon1, indices[-2], indices[-1], winding ^ 3))
                    {
                        indices[1] = indices[-2];
                        indices[2] = indices[-1];
                        indices[0] = indices[-1];
                        indices[-2] = indices[-1];
                        indices += 3;
                        winding ^= 3;
                    }
                }
                *indices++ = index;
            }
            else if (NULL == polygon3 ||
                     _rpTriStripPolygonStripIndex(polygon3, indices[-3], index, testIndex, &testIndex))
            {
                index1 = indices[-3];
                *indices = indices[-1];
                indices++;
                if (winding)
                {
                    if (_rpTriStripPolygonWindingCorrect(polygon1, indices[-1], index1, winding))
                    {
                        winding ^= 3;
                    }
                    else
                    {
                        *indices = indices[-1];
                        indices++;
                    }
                }
                *indices++ = index1;
                *indices++ = index;
            }
            else
            {
                index1 = indices[-3];
                *indices = indices[-1];
                indices++;
                if (winding)
                {
                    if (_rpTriStripPolygonWindingCorrect(polygon1, indices[-1], index, winding))
                    {
                        winding ^= 3;
                    }
                    else
                    {
                        *indices = indices[-1];
                        indices++;
                    }
                }
                *indices++ = index;
                *indices++ = index1;
            }
        }

        rwLinkListRemoveLLLink(curr);
        rwLLLinkInitialize(curr);

        for (curr = rwLinkListGetFirstLLLink(&inMesh->polygonEndList); curr != end; curr = rwLLLinkGetNext(curr))
        {
            _rpTriStripGetStrip(curr, &polygon1, &polygon2, &polygon3, &index1, &index2, &index3);
            if (index1 == indices[-1])
            {
                if (!winding || _rpTriStripPolygonWindingCorrect(polygon1, index1, index2, winding))
                {
                    if (winding)
                    {
                        winding ^= 3;
                    }

                    break;
                }
            }
        }

        if (curr == end && winding)
        {
            for (curr = rwLinkListGetFirstLLLink(&inMesh->polygonEndList); curr != end; curr = rwLLLinkGetNext(curr))
            {
                _rpTriStripGetStrip(curr, &polygon1, &polygon2, &polygon3, &index1, &index2, &index3);
                if (index1 == indices[-1])
                {
                    *indices++ = index1;
                    break;
                }
            }
        }

        if (curr == end)
        {
            for (curr = rwLinkListGetFirstLLLink(&inMesh->polygonEndList); curr != end; curr = rwLLLinkGetNext(curr))
            {
                _rpTriStripGetStrip(curr, &polygon1, &polygon2, &polygon3, &index1, &index2, &index3);
                if (index1 == indices[-2])
                {
                    if (!winding || _rpTriStripPolygonWindingCorrect(polygon1, index1, index2, winding ^ 3))
                    {
                        *indices++ = index1;
                        break;
                    }
                }

                if (index2 == indices[-1])
                {
                    if (!winding || _rpTriStripPolygonWindingCorrect(polygon1, index1, index2, winding ^ 3))
                    {
                        *indices++ = index2;
                        break;
                    }
                }
            }
        }

        if (winding && curr == end)
        {
            for (curr = rwLinkListGetFirstLLLink(&inMesh->polygonEndList); curr != end; curr = rwLLLinkGetNext(curr))
            {
                _rpTriStripGetStrip(curr, &polygon1, &polygon2, &polygon3, &index1, &index2, &index3);
                if (index1 == indices[-2])
                {
                    winding ^= 3;
                    *indices++ = index1;
                    *indices++ = index1;
                    break;
                }

                if (index2 == indices[-1])
                {
                    winding ^= 3;
                    *indices++ = index2;
                    *indices++ = index2;
                    break;
                }
            }
        }
    }

    outMesh->numIndices = indices - outMesh->indices;
}

RpMeshHeader *RpBuildMeshGenerateTrivialTriStrip(RpBuildMesh *buildMesh, void *data __attribute__((unused)))
{
    RpMeshHeader *result;
    RpBuildMeshTriangle *meshTriangles;
    RwUInt32 numIndices;
    RwUInt32 numTriangles;
    RwInt32 numStrips;
    RwUInt32 meshSize;
    RxVertexIndex *FillStripInds;
    RpMesh *FillStripEl;

    numTriangles = buildMesh->numTriangles;
    meshTriangles = buildMesh->meshTriangles;
    numStrips = numTriangles;
    numIndices = numTriangles * 3;

    meshSize = sizeof(RpMeshHeader) + numStrips * sizeof(RpMesh) + numIndices * sizeof(RxVertexIndex);
    result = _rpMeshHeaderCreate(meshSize);
    memset(result, 0xCD, meshSize);

    result->flags = rpMESHHEADERTRISTRIP;
    result->numMeshes = numStrips;
    result->serialNum = 0;
    result->totalIndicesInMesh = numIndices;
    result->firstMeshOffset = 0;

    FillStripEl = (RpMesh *)(result + 1);
    FillStripInds = (RxVertexIndex *)(FillStripEl + numStrips);
    while (--numStrips >= 0)
    {
        FillStripEl->indices = FillStripInds;
        FillStripEl->numIndices = 3;
        FillStripEl->material = meshTriangles->material;
        *FillStripInds++ = meshTriangles->vertIndex[0];
        *FillStripInds++ = meshTriangles->vertIndex[1];
        *FillStripInds++ = meshTriangles->vertIndex[2];
        FillStripEl++;
        meshTriangles++;
    }

    return result;
}

RpMeshHeader *RpBuildMeshGenerateDefaultTriStrip(RpBuildMesh *buildMesh, void *data __attribute__((unused)))
{
    return TriStripMeshGenerate(buildMesh, FALSE, TRUE);
}

RpMeshHeader *RpBuildMeshGenerateDefaultIgnoreWindingTriStrip(RpBuildMesh *buildMesh,
                                                              void *data __attribute__((unused)))
{
    return TriStripMeshGenerate(buildMesh, FALSE, FALSE);
}

RpMeshHeader *RpBuildMeshGeneratePreprocessTriStrip(RpBuildMesh *buildMesh, void *data __attribute__((unused)))
{
    return TriStripMeshGenerate(buildMesh, TRUE, TRUE);
}

RpMeshHeader *RpBuildMeshGeneratePreprocessIgnoreWindingTriStrip(RpBuildMesh *buildMesh,
                                                                 void *data __attribute__((unused)))
{
    return TriStripMeshGenerate(buildMesh, TRUE, FALSE);
}

static RwBool TriStripStripTrisExhaustive(RpBuildMeshTriangle *triList, RwUInt32 numTris, TriStripList *stripList)
{
    Edge *edgelist = NULL;
    TriStripListEntry *newStrip, *buildStrip, *revBuildStrip;
    RwUInt32 i;
    RwUInt32 trisUsed = 0;
    TriBinList binListArray[4];
    TriBinEntry **binEntryArray;
    Edge *nextEdge = NULL;
    Edge *firstEdge = NULL;
    RwUInt32 offset = 0;
    MeshOpFreeLists meshOpFreeLists;
    TriBinEntry *bestTri;
    RwInt32 bestLength = 0;

    binListArray[0].head = NULL;
    binListArray[1].head = NULL;
    binListArray[2].head = NULL;
    binListArray[3].head = NULL;

    meshOpFreeLists.binEntryFreeList = NULL;
    meshOpFreeLists.edgeFreeList = NULL;

    binEntryArray = TriStripBinEntryArrayCreate(numTris, &meshOpFreeLists, &edgelist, triList);

    for (i = 0; i < numTris; i++)
    {
        binEntryArray[i]->next = binListArray[binEntryArray[i]->adjCount].head;
        if (binEntryArray[i]->next)
        {
            binEntryArray[i]->next->prev = binEntryArray[i];
        }
        binListArray[binEntryArray[i]->adjCount].head = binEntryArray[i];
        binEntryArray[i]->prev = NULL;
    }

    buildStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
    buildStrip->stripSize = (numTris * 2) + 2;
    buildStrip->stripLen = 0;
    buildStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * buildStrip->stripSize, 0);

    revBuildStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
    revBuildStrip->stripSize = (numTris * 2) + 2;
    revBuildStrip->stripLen = 0;
    revBuildStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * revBuildStrip->stripSize, 0);

    while (trisUsed < numTris)
    {
        if (binListArray[0].head)
        {
            RwUInt32 tri = binListArray[0].head->tri;

            newStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
            newStrip->next = stripList->head;
            stripList->head = newStrip;
            newStrip->stripSize = 3;
            newStrip->stripLen = 3;
            newStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * 3, 0);
            newStrip->strip[0] = triList[tri].vertIndex[0];
            newStrip->strip[1] = triList[tri].vertIndex[1];
            newStrip->strip[2] = triList[tri].vertIndex[2];
            binListArray[0].head->used = TRUE;
            binListArray[0].head = binListArray[0].head->next;
            if (binListArray[0].head)
            {
                binListArray[0].head->prev = NULL;
            }
            trisUsed++;
        }
        else
        {
            RpBuildMeshTriangle *source;
            RwInt32 startTrisUsed;

            bestLength = -0x7FFFFFFF - 1;
            for (i = 1; i < 4; i++)
            {
                TriBinEntry *entry = binListArray[i].head;

                while (entry)
                {
                    RwUInt32 j;
                    RwInt32 length;

                    for (j = 0; j < 3; j++)
                    {
                        if (EDGEAVAIL(entry->edge[(1 + j) % 3]))
                        {
                            RwUInt32 k;

                            for (k = 0; k < numTris; k++)
                            {
                                binEntryArray[k]->used2 = binEntryArray[k]->used;
                            }

                            switch (j)
                            {
                            case 0:
                                nextEdge = entry->edge[1];
                                firstEdge = entry->edge[0];
                                break;
                            case 1:
                                nextEdge = entry->edge[2];
                                firstEdge = entry->edge[1];
                                break;
                            case 2:
                                nextEdge = entry->edge[0];
                                firstEdge = entry->edge[2];
                                break;
                            }

                            source = &triList[entry->tri];

                            buildStrip->strip[0] = source->vertIndex[(0 + j) % 3];
                            buildStrip->strip[1] = source->vertIndex[(1 + j) % 3];
                            buildStrip->strip[2] = source->vertIndex[(2 + j) % 3];
                            buildStrip->stripLen = 3;

                            TriStripMarkTriUsed(entry, binListArray, 1);
                            length = TriStripFollow(buildStrip, nextEdge, binListArray, triList, 1) + 1;
                            length = length + (length - buildStrip->stripLen);

                            if (length > bestLength)
                            {
                                bestTri = entry;
                                offset = j;
                                bestLength = length;
                            }
                        }
                    }

                    entry = entry->next;
                }
            }

            switch (offset)
            {
            case 0:
                nextEdge = bestTri->edge[1];
                firstEdge = bestTri->edge[0];
                break;
            case 1:
                nextEdge = bestTri->edge[2];
                firstEdge = bestTri->edge[1];
                break;
            case 2:
                nextEdge = bestTri->edge[0];
                firstEdge = bestTri->edge[2];
                break;
            }

            source = &triList[bestTri->tri];

            buildStrip->strip[0] = source->vertIndex[(0 + offset) % 3];
            buildStrip->strip[1] = source->vertIndex[(1 + offset) % 3];
            buildStrip->strip[2] = source->vertIndex[(2 + offset) % 3];
            buildStrip->stripLen = 3;

            TriStripMarkTriUsed(bestTri, binListArray, 4);
            trisUsed++;
            trisUsed += TriStripFollow(buildStrip, nextEdge, binListArray, triList, 4);

            if (EDGEAVAIL(firstEdge))
            {
                revBuildStrip->strip[0] = buildStrip->strip[1];
                revBuildStrip->strip[1] = buildStrip->strip[0];
                revBuildStrip->stripLen = 2;
                trisUsed += TriStripFollow(revBuildStrip, firstEdge, binListArray, triList, 4);

                if (revBuildStrip->stripLen & 1)
                {
                    revBuildStrip->strip[revBuildStrip->stripLen] = revBuildStrip->strip[revBuildStrip->stripLen - 2];
                    revBuildStrip->stripLen++;
                }

                newStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
                newStrip->next = stripList->head;
                stripList->head = newStrip;
                newStrip->stripSize = buildStrip->stripLen + revBuildStrip->stripLen - 2;
                newStrip->stripLen = 0;
                newStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * newStrip->stripSize, 0);
                while (revBuildStrip->stripLen > 2)
                {
                    newStrip->strip[newStrip->stripLen] = revBuildStrip->strip[revBuildStrip->stripLen - 1];
                    newStrip->stripLen++;
                    revBuildStrip->stripLen--;
                }
                memcpy(&newStrip->strip[newStrip->stripLen], buildStrip->strip,
                       sizeof(RwUInt32) * buildStrip->stripLen);
                newStrip->stripLen = newStrip->stripSize;
            }
            else
            {
                newStrip = (TriStripListEntry *)RwFreeListAlloc(RWMESHGLOBAL(triStripListEntryFreeList), 0);
                newStrip->next = stripList->head;
                stripList->head = newStrip;
                newStrip->stripSize = buildStrip->stripLen;
                newStrip->stripLen = buildStrip->stripLen;
                newStrip->strip = (RwUInt16 *)RwMalloc(sizeof(RwUInt32) * buildStrip->stripLen, 0);
                memcpy(newStrip->strip, buildStrip->strip, buildStrip->stripLen * sizeof(RwUInt32));
            }
        }
    }

    RwFree(revBuildStrip->strip);
    revBuildStrip->strip = NULL;
    RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), revBuildStrip);
    RwFree(buildStrip->strip);
    buildStrip->strip = NULL;
    RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), buildStrip);

    TriStripBinEntryArrayDestroy(numTris, &meshOpFreeLists, edgelist, binEntryArray);

    return TRUE;
}

static RpMeshHeader *BuildMeshGenerateExhaustiveTriStrip(RpBuildMesh *buildMesh, void *data __attribute__((unused)),
                                                         RwBool maintainWinding)
{
    RpMeshHeader *result;
    RpBuildMeshTriangle **triPointers;
    RpMesh *meshEl;
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 numMats;
    RwUInt32 meshSize;
    RwUInt32 triPointerIndex;
    RpBuildMeshTriangle **tempTriPtr;
    RpBuildMeshTriangle *triList;
    TriStripList stripList;
    TriStripListEntry *stripPtr;
    RwUInt16 numOutMeshes = 0;
    RwUInt16 numAllocatedOutMeshes = 0;
    RxVertexIndex *stripMeshInds;
    RpMesh **outMeshes;
    RpMesh *outMeshInfo = NULL;
    RwUInt32 totalIndices;

    triPointers = (RpBuildMeshTriangle **)RwMalloc(sizeof(RpBuildMeshTriangle *) * buildMesh->numTriangles, 0);
    if (!triPointers)
    {
        return NULL;
    }

    for (i = 0; i < buildMesh->numTriangles; i++)
    {
        triPointers[i] = &(buildMesh->meshTriangles[i]);
    }

    qsort(triPointers, buildMesh->numTriangles, sizeof(RpBuildMeshTriangle *), SortPolygons);

    numMats = 1;
    if (buildMesh->numTriangles > 1)
    {
        RpMaterial *lastMat = triPointers[0]->material;

        for (i = 1; i < buildMesh->numTriangles; i++)
        {
            if (triPointers[i]->material != lastMat)
            {
                numMats++;
                lastMat = triPointers[i]->material;
            }
        }
    }

    outMeshes = (RpMesh **)RwMalloc(sizeof(RpMesh *) * numMats, 0);
    outMeshInfo = (RpMesh *)RwMalloc(sizeof(RpMesh) * numMats, 0);

    numMats = 1;
    outMeshInfo[0].material = triPointers[0]->material;
    outMeshInfo[0].numIndices = 0;
    outMeshInfo[0].indices = NULL;
    if (buildMesh->numTriangles > 1)
    {
        for (i = 0; i < buildMesh->numTriangles - 1; i++)
        {
            if (triPointers[i]->material != triPointers[i + 1]->material)
            {
                outMeshInfo[numMats].material = triPointers[i + 1]->material;
                outMeshInfo[numMats].numIndices = i + 1;
                outMeshInfo[numMats].indices = NULL;
                outMeshInfo[numMats - 1].numIndices = (i + 1) - outMeshInfo[numMats - 1].numIndices;
                numMats++;
            }
        }
    }
    outMeshInfo[numMats - 1].numIndices = buildMesh->numTriangles - outMeshInfo[numMats - 1].numIndices;

    RWMESHGLOBAL(triStripListEntryFreeList) =
        RwFreeListCreate(sizeof(TriStripListEntry), (buildMesh->numTriangles / 10) + 5, 4);

    tempTriPtr = triPointers;
    triPointerIndex = 0;
    stripList.head = NULL;
    for (i = 0; i < numMats; i++)
    {
        triList = (RpBuildMeshTriangle *)RwMalloc(sizeof(RpBuildMeshTriangle) * outMeshInfo[i].numIndices, 0);
        for (j = 0; j < outMeshInfo[i].numIndices; j++)
        {
            triList[j] = **tempTriPtr++;
        }

        TriStripStripTrisExhaustive(triList, outMeshInfo[i].numIndices, &stripList);
        TriStripJoin(&stripList, maintainWinding);

        stripPtr = stripList.head;
        while (stripPtr)
        {
            RwUInt32 bytes;

            bytes = sizeof(RpMesh) + (stripPtr->stripLen * sizeof(RxVertexIndex));
            meshEl = (RpMesh *)RwMalloc(bytes, 0);
            meshEl->material = outMeshInfo[i].material;
            meshEl->numIndices = stripPtr->stripLen;
            meshEl->indices = (RxVertexIndex *)(meshEl + 1);
            for (j = 0; j < meshEl->numIndices; j++)
            {
                meshEl->indices[j] = stripPtr->strip[j];
            }

            outMeshes[numOutMeshes] = meshEl;
            numOutMeshes++;
            stripPtr = stripPtr->next;
        }

        while (NULL != stripList.head)
        {
            stripPtr = stripList.head;
            stripList.head = stripPtr->next;
            RwFree(stripPtr->strip);
            stripPtr->strip = NULL;
            RwFreeListFree(RWMESHGLOBAL(triStripListEntryFreeList), stripPtr);
        }

        RwFree(triList);
        triList = NULL;
    }

    RwFreeListDestroy(RWMESHGLOBAL(triStripListEntryFreeList));
    RWMESHGLOBAL(triStripListEntryFreeList) = NULL;

    meshSize = sizeof(RpMeshHeader);
    totalIndices = 0;
    for (i = 0; i < numOutMeshes; i++)
    {
        RwUInt32 indexSize;

        indexSize = sizeof(RxVertexIndex) * outMeshes[i]->numIndices;
        meshSize += sizeof(RpMesh) + indexSize;
        totalIndices += outMeshes[i]->numIndices;
    }

    result = _rpMeshHeaderCreate(meshSize);
    result->flags = rpMESHHEADERTRISTRIP;
    result->numMeshes = numOutMeshes;
    result->serialNum = RWMESHGLOBAL(nextSerialNum);
    result->firstMeshOffset = 0;
    result->totalIndicesInMesh = totalIndices;
    RWMESHGLOBAL(nextSerialNum)++;

    meshEl = (RpMesh *)(result + 1);
    stripMeshInds = (RxVertexIndex *)(meshEl + numOutMeshes);
    for (i = 0; i < numOutMeshes; i++)
    {
        meshEl->indices = stripMeshInds;
        meshEl->numIndices = outMeshes[i]->numIndices;
        meshEl->material = outMeshes[i]->material;
        meshSize = (sizeof(RxVertexIndex) * outMeshes[i]->numIndices);
        memcpy(stripMeshInds, outMeshes[i]->indices, meshSize);
        stripMeshInds += meshEl->numIndices;
        RwFree(outMeshes[i]);
        outMeshes[i] = NULL;
        meshEl++;
    }

    RwFree(triPointers);
    triPointers = NULL;

    RwFree(outMeshes);
    outMeshes = NULL;

    RwFree(outMeshInfo);
    outMeshInfo = NULL;

    return result;
}

RpMeshHeader *RpBuildMeshGenerateExhaustiveTriStrip(RpBuildMesh *buildMesh, void *data)
{
    return BuildMeshGenerateExhaustiveTriStrip(buildMesh, data, TRUE);
}

RpMeshHeader *RpBuildMeshGenerateExhaustiveIgnoreWindingTriStrip(RpBuildMesh *buildMesh, void *data)
{
    return BuildMeshGenerateExhaustiveTriStrip(buildMesh, data, FALSE);
}

RwUInt32 RpTriStripDefaultCost(RpTriStripPolygon *startPolygon, RwUInt32 testFrame, void *data __attribute__((unused)))
{
    RwUInt32 cost;
    RpTriStripPolygon *polygon, *next, *next2, *next3;
    RwUInt32 beforeFan, afterFan;

    cost = 40000;
    beforeFan = 1;
    afterFan = 0;

    polygon = startPolygon;
    polygon->testFrame = testFrame;
    next = RpTriStripPolygonFollowStrip(polygon, NULL);
    if (next)
    {
        next->testFrame = testFrame;
        next2 = RpTriStripPolygonFollowStrip(next, polygon);
        if (next2)
        {
            next2->testFrame = testFrame;
            next3 = RpTriStripPolygonFollowStrip(next2, next);
        }
        else
        {
            next3 = NULL;
        }
    }
    else
    {
        next2 = NULL;
        next3 = NULL;
    }

    while (next3)
    {
        next3->testFrame = testFrame;
        if (_rpTriStripPolygonSharedVertex4(polygon, next, next2, next3))
        {
            cost += 10000;
            afterFan = 1;
        }
        else if (afterFan)
        {
            afterFan++;
        }
        else
        {
            beforeFan++;
        }

        polygon = next;
        next = next2;
        next2 = next3;
        next3 = RpTriStripPolygonFollowStrip(next2, next);
    }

    return cost + RwMin(afterFan, beforeFan);
}

RpTriStripMesh *RpTriStripMeshTunnel(RpTriStripMesh *mesh, void *data)
{
    RpTriStripTunnelData *tunnelData;
    RpTriStripTunnel *tunnel;
    RwLLLink *curr, *end;
    _rpTriStripTunnelStack *stack;
    RwUInt32 numTunnels;
    RwReal coeff;
    RwReal minCoeff;

    tunnelData = (RpTriStripTunnelData *)data;
    if (tunnelData->lengthLimit)
    {
        tunnel =
            (RpTriStripTunnel *)RwMalloc(sizeof(RpTriStripTunnel) + tunnelData->lengthLimit * sizeof(RpTriStripEdge *) +
                                             (tunnelData->lengthLimit + 1) * sizeof(RpTriStripPolygon *),
                                         0);
        tunnel->edges = (RpTriStripEdge **)(tunnel + 1);
        tunnel->polygons = (RpTriStripPolygon **)(tunnel->edges + tunnelData->lengthLimit);
        tunnel->length = 0;
        tunnel->maxLength = 1;
        stack = (_rpTriStripTunnelStack *)RwMalloc(sizeof(_rpTriStripTunnelStack) * 3 * tunnelData->lengthLimit, 0);

        minCoeff = pow(0.001f, tunnelData->quality);
        coeff = 0.0f;
        do
        {
            numTunnels = 0;
            curr = rwLinkListGetFirstLLLink(&mesh->polygonEndList);
            end = rwLinkListGetTerminator(&mesh->polygonEndList);
            while (curr != end)
            {
                tunnel->polygons[0] = rwLLLinkGetData(curr, RpTriStripPolygon, inEndLink);
                if (_rpTriStripTunnelFind(tunnel, tunnelData, stack))
                {
                    _rpTriStripMeshComplementTunnel(mesh, tunnel);
                    tunnel->length = 0;
                    numTunnels++;
                    curr = rwLinkListGetFirstLLLink(&mesh->polygonEndList);
                }
                else
                {
                    curr = rwLLLinkGetNext(curr);
                }
            }

            coeff = coeff * 0.5f + (RwReal)numTunnels / (RwReal)mesh->numPolygons;
            tunnel->maxLength++;
        } while (coeff >= minCoeff && tunnel->maxLength < tunnelData->lengthLimit);

        RwFree(stack);
        RwFree(tunnel);
    }

    return mesh;
}

RpTriStripMesh *RpTriStripMeshQuick(RpTriStripMesh *mesh, void *data __attribute__((unused)))
{
    RwLLLink *end, *curr;
    RwLinkList adjList[4];
    RwUInt32 i, j;
    RpTriStripPolygon *polygon;
    RwUInt32 bestLength, bestDir;
    RwUInt32 testFrame;

    for (i = 0; i < 4; i++)
    {
        rwLinkListInitialize(&adjList[i]);
    }

    curr = rwLinkListGetFirstLLLink(&mesh->polygonUsedList);
    end = rwLinkListGetTerminator(&mesh->polygonUsedList);
    while (curr != end)
    {
        RwUInt32 adj;
        RpTriStripEdge *edge;

        polygon = rwLLLinkGetData(curr, RpTriStripPolygon, inUsedLink);
        adj = 0;
        for (i = 0; i < polygon->numEdges; i++)
        {
            edge = polygon->edges[i];

            if ((NULL != edge->poly1 && edge->poly1 != polygon) || (NULL != edge->poly2 && edge->poly2 != polygon))
            {
                adj++;
            }
        }

        rwLinkListAddLLLink(&adjList[adj], &polygon->inFreeLink);
        curr = rwLLLinkGetNext(curr);
    }

    testFrame = 0;

    i = 0;
    while (i < 4)
    {
        curr = rwLinkListGetFirstLLLink(&adjList[i]);
        end = rwLinkListGetTerminator(&adjList[i]);

        if (curr != end)
        {
            RpTriStripEdge *edge, *next;
            RpTriStripPolygon *test;
            RxVertexIndex oldIndex;

            bestLength = 0;
            bestDir = 0;
            polygon = rwLLLinkGetData(curr, RpTriStripPolygon, inFreeLink);

            for (j = 0; j < 6; j++)
            {
                RwUInt32 length;

                length = 1;
                edge = polygon->edges[j % 3];
                test = polygon == edge->poly1 ? edge->poly2 : edge->poly1;
                if (test != NULL && rwLLLinkAttached(&test->inFreeLink))
                {
                    oldIndex = j < 3 ? edge->vert1 : edge->vert2;
                    testFrame++;
                    if (!testFrame)
                    {
                        testFrame = 1;
                    }
                    polygon->testFrame = testFrame;

                    while (test != NULL && testFrame != test->testFrame)
                    {
                        test->testFrame = testFrame;
                        length++;

                        next = _rpTriStripEdgeFindNext(edge, test, oldIndex, testFrame);

                        if (next)
                        {
                            if (edge->vert1 == next->vert1 || edge->vert1 == next->vert2)
                            {
                                oldIndex = edge->vert1;
                            }
                            else
                            {
                                oldIndex = edge->vert2;
                            }

                            test = test == next->poly1 ? next->poly2 : next->poly1;
                            edge = next;
                        }
                        else
                        {
                            test = NULL;
                        }
                    }
                }

                if (length > bestLength)
                {
                    bestLength = length;
                    bestDir = j;
                }
            }

            rwLinkListRemoveLLLink(&polygon->inFreeLink);
            rwLLLinkInitialize(&polygon->inFreeLink);

            edge = polygon->edges[bestDir % 3];
            test = polygon == edge->poly1 ? edge->poly2 : edge->poly1;
            if (test != NULL && rwLLLinkAttached(&test->inFreeLink))
            {
                oldIndex = bestDir < 3 ? edge->vert1 : edge->vert2;

                while (test != NULL && 0 != test->testFrame)
                {
                    edge->strip = TRUE;
                    test->testFrame = 0;

                    rwLinkListRemoveLLLink(&test->inFreeLink);
                    rwLLLinkInitialize(&test->inFreeLink);

                    next = _rpTriStripEdgeFindNext(edge, test, oldIndex, 0);

                    if (next)
                    {
                        if (edge->vert1 == next->vert1 || edge->vert1 == next->vert2)
                        {
                            oldIndex = edge->vert1;
                        }
                        else
                        {
                            oldIndex = edge->vert2;
                        }

                        rwLinkListRemoveLLLink(&test->inEndLink);
                        rwLLLinkInitialize(&test->inEndLink);
                        test = test == next->poly1 ? next->poly2 : next->poly1;
                        edge = next;
                    }
                    else
                    {
                        test = NULL;
                    }
                }
            }

            {
                RpTriStripPolygon *prev, *curr, *next;

                prev = NULL;
                curr = polygon;
                next = RpTriStripPolygonFollowStrip(curr, prev);
                while (next)
                {
                    prev = curr;
                    curr = next;
                    next = RpTriStripPolygonFollowStrip(curr, prev);
                }

                while (curr)
                {
                    for (j = 0; j < 3; j++)
                    {
                        RpTriStripPolygon *temp;

                        temp = curr == curr->edges[j]->poly1 ? curr->edges[j]->poly2 : curr->edges[j]->poly1;
                        if (temp != NULL && rwLLLinkAttached(&temp->inFreeLink))
                        {
                            rwLinkListRemoveLLLink(&temp->inFreeLink);
                            rwLLLinkInitialize(&temp->inFreeLink);
                            rwLinkListAddLLLink(&adjList[_rpTriStripPolygonAdjCount(temp)], &temp->inFreeLink);
                        }
                    }

                    next = curr;
                    curr = prev;
                    prev = curr ? RpTriStripPolygonFollowStrip(curr, next) : NULL;
                }
            }

            i = 0;
        }
        else
        {
            i++;
        }
    }

    return mesh;
}

RpTriStripPolygon *RpTriStripPolygonFollowStrip(RpTriStripPolygon *curr, RpTriStripPolygon *prev)
{
    RwUInt32 i;

    for (i = 0; i < curr->numEdges; i++)
    {
        RpTriStripEdge *next = curr->edges[i];

        if (next->strip && next->poly1 != prev && next->poly2 != prev)
        {
            return next->poly1 == curr ? next->poly2 : next->poly1;
        }
    }

    return NULL;
}

RpMeshHeader *RpBuildMeshGenerateTriStrip(RpBuildMesh *buildMesh, void *data)
{
    RpBuildMeshTriangle **triangles;
    RpTriStripMesh **meshes;
    RwUInt32 i;
    RwUInt32 numMaterials;
    RwUInt32 materialNum;
    RwUInt32 materialStart;
    RpTriStripData *triStripData;
    RpMeshHeader *header;
    RpMesh *mesh;
    RxVertexIndex *indices;

    triStripData = (RpTriStripData *)data;

    triangles = (RpBuildMeshTriangle **)RwMalloc(sizeof(RpBuildMeshTriangle *) * buildMesh->numTriangles, 0);
    for (i = 0; i < buildMesh->numTriangles; i++)
    {
        triangles[i] = &buildMesh->meshTriangles[i];
    }

    qsort(triangles, buildMesh->numTriangles, sizeof(RpBuildMeshTriangle *), SortPolygons);

    numMaterials = 1;
    for (i = 1; i < buildMesh->numTriangles; i++)
    {
        if (triangles[i - 1]->material != triangles[i]->material)
        {
            numMaterials++;
        }
    }

    meshes = (RpTriStripMesh **)RwMalloc(sizeof(RpTriStripMesh *) * numMaterials, 0);

    materialStart = 0;
    materialNum = 0;
    for (i = 1; i < buildMesh->numTriangles; i++)
    {
        if (triangles[i - 1]->material != triangles[i]->material)
        {
            meshes[materialNum] = _rpTriStripMeshCreate(&triangles[materialStart], i - materialStart);
            triStripData->stripCB(meshes[materialNum], triStripData->data);
            materialNum++;
            materialStart = i;
        }
    }
    meshes[materialNum] = _rpTriStripMeshCreate(&triangles[materialStart], i - materialStart);
    triStripData->stripCB(meshes[materialNum], triStripData->data);

    header = (RpMeshHeader *)RwMalloc(
        sizeof(RpMeshHeader) + numMaterials * sizeof(RpMesh) + buildMesh->numTriangles * 6 * sizeof(RxVertexIndex), 0);
    header->flags = rpMESHHEADERTRISTRIP;
    header->numMeshes = numMaterials;
    header->serialNum = 0;
    header->totalIndicesInMesh = 0;
    header->firstMeshOffset = 0;

    mesh = (RpMesh *)(header + 1);
    indices = (RxVertexIndex *)(mesh + numMaterials);
    materialNum = 0;
    for (i = 1; i < buildMesh->numTriangles; i++)
    {
        if (triangles[i - 1]->material != triangles[i]->material)
        {
            mesh->indices = indices;
            mesh->material = triangles[i - 1]->material;
            _rpTriStripMeshCreateOutput(meshes[materialNum], mesh, triStripData);
            indices += mesh->numIndices;
            header->totalIndicesInMesh += mesh->numIndices;
            mesh++;
            materialNum++;
        }
    }
    mesh->indices = indices;
    mesh->material = triangles[i - 1]->material;
    _rpTriStripMeshCreateOutput(meshes[materialNum], mesh, triStripData);
    indices += mesh->numIndices;
    header->totalIndicesInMesh += mesh->numIndices;

    header = (RpMeshHeader *)RwRealloc(header, (RwUInt8 *)indices - (RwUInt8 *)header, 0);

    mesh = (RpMesh *)(header + 1);
    indices = (RxVertexIndex *)(mesh + numMaterials);
    for (i = 0; i < numMaterials; i++)
    {
        mesh->indices = indices;
        indices += mesh->numIndices;
        mesh++;
    }

    for (i = 0; i < numMaterials; i++)
    {
        RwFree(meshes[i]);
    }
    RwFree(meshes);

    return header;
}

RwBool RpMeshSetTriStripMethod(RpTriStripMeshCallBack callback, void *data)
{
    if (!callback)
    {
        callback = RpBuildMeshGenerateDefaultTriStrip;
        data = NULL;
    }

    MeshopStatic.meshTristripMethod = callback;
    MeshopStatic.data = data;

    return TRUE;
}

RwBool RpMeshGetTriStripMethod(RpTriStripMeshCallBack *callback, void **data)
{
    if (callback)
    {
        *callback = MeshopStatic.meshTristripMethod;
    }
    if (data)
    {
        *data = MeshopStatic.data;
    }

    return TRUE;
}

RpMeshHeader *_rpTriListMeshGenerate(RpBuildMesh *buildMesh, void *data __attribute__((unused)))
{
    RpBuildMeshTriangle **triPointers;

    triPointers = (RpBuildMeshTriangle **)RwMalloc(sizeof(RpBuildMeshTriangle *) * buildMesh->numTriangles, 0);
    if (triPointers)
    {
        RpMeshHeader *result;
        RwUInt32 i;
        RwUInt32 numMats;
        RwUInt32 meshSize;
        RpMesh *meshEl;
        RxVertexIndex *meshTriInds;

        for (i = 0; i < buildMesh->numTriangles; i++)
        {
            triPointers[i] = &buildMesh->meshTriangles[i];
        }

        qsort(triPointers, buildMesh->numTriangles, sizeof(RpBuildMeshTriangle *), SortPolygons);

        numMats = 1;
        {
            RpMaterial *lastMat = triPointers[0]->material;

            for (i = 1; i < buildMesh->numTriangles; i++)
            {
                if (triPointers[i]->material != lastMat)
                {
                    numMats++;
                }
                lastMat = triPointers[i]->material;
            }
        }

        meshSize =
            sizeof(RpMeshHeader) + sizeof(RpMesh) * numMats + sizeof(RxVertexIndex) * buildMesh->numTriangles * 3;
        result = _rpMeshHeaderCreate(meshSize);
        if (!result)
        {
            RwFree(triPointers);
            RWERROR((E_RW_NOMEM, meshSize));
            return NULL;
        }

        result->flags = 0;
        result->numMeshes = 1;
        result->serialNum = RWMESHGLOBAL(nextSerialNum);
        result->firstMeshOffset = 0;

        result->totalIndicesInMesh = buildMesh->numTriangles * 3;
        RWMESHGLOBAL(nextSerialNum)++;

        meshEl = (RpMesh *)(result + 1);
        meshTriInds = (RxVertexIndex *)(meshEl + numMats);

        meshEl->numIndices = 0;
        meshEl->material = triPointers[0]->material;
        meshEl->indices = meshTriInds;

        i = 0;
        do
        {
            if (triPointers[i]->material != meshEl->material)
            {
                meshEl++;
                meshEl->numIndices = 0;
                meshEl->material = triPointers[i]->material;
                meshEl->indices = meshTriInds;

                result->numMeshes++;
            }

            meshTriInds[0] = triPointers[i]->vertIndex[0];
            meshTriInds[1] = triPointers[i]->vertIndex[1];
            meshTriInds[2] = triPointers[i]->vertIndex[2];

            meshEl->numIndices += 3;

            i++;
            meshTriInds += 3;
        } while (i < buildMesh->numTriangles);

        _rpMeshHeaderForAllMeshes(result, SortPolygonsInTriListMesh, NULL);

        RwFree(triPointers);

        return result;
    }

    RWERROR((E_RW_NOMEM, sizeof(RpBuildMeshTriangle *) * buildMesh->numTriangles));
    return NULL;
}

RpMeshHeader *_rpMeshOptimise(RpBuildMesh *mesh, RwUInt32 flags)
{
    RpTriStripMeshCallBack func;
    void *data;

    if (!mesh)
    {
        return NULL;
    }

    if (mesh->numTriangles)
    {
        RpMeshHeader *newMesh;

        if (flags & rpMESHHEADERTRISTRIP)
        {
            func = MeshopStatic.meshTristripMethod;
            data = MeshopStatic.data;
        }
        else
        {
            func = _rpTriListMeshGenerate;
            data = NULL;
        }

        newMesh = func(mesh, data);
        if (!newMesh)
        {
            return NULL;
        }

        _rpBuildMeshDestroy(mesh);
        return newMesh;
    }

    _rpBuildMeshDestroy(mesh);
    return &MeshopStatic.nullMeshHeader;
}
