// Not matching yet: a partial draft. Only _rwPalQuantTerm and DeleteOctTree match; the rest of the unit isn't drafted
// (AddImage with InitLeaf/GetOctAdr/AllocateToLeaf inlined, assignindex, addvolume, nMaximize with nVol/nVar/nCut,
// CountLeafs, ExtractNodes, ResolvePalette, MatchImage with GetIndex). _rwPalQuantInit is 104 bytes against 344: the
// original stores the first 32 entries of splice[] as constants (bit i of the index spread to bit 16 - 4i), fully
// unrolled; both loop forms here stay loops. The locals are i, maxval, j and a block-scoped OctantMap mask (DWARF).
#include "palquant.h"
#include "../../src/plcore/badevice.h"
#include "../../src/plcore/balibtyp.h"
#include "../../src/plcore/batypes.h"

typedef unsigned long OctantMap;

static OctantMap splice[256];

static void InitBranch(BranchNode *node)
{
    RwInt32 i;

    for (i = 0; i < 16; i++)
        node->dir[i] = NULL;
}

static OctNode *CreateCube(RwFreeList *fl)
{
    OctNode *cube = (OctNode *)RwFreeListAlloc(fl, 0);

    InitBranch(&cube->Branch);

    return cube;
}

RwBool _rwPalQuantInit(rwPalQuant *pq)
{
    int i, maxval, j;

    maxval = 1 << 5;
    for (i = 0; i < maxval; i++)
    {
        OctantMap mask = 0;

        for (j = 0; j < 5; j++)
            mask |= (i & (1 << j)) ? (1 << ((4 - j) * 4)) : 0;
        splice[i] = mask;
    }

    pq->Mcube = (box *)RwCalloc(sizeof(box), 256, 0);
    pq->Mvv = (float *)RwCalloc(sizeof(float), 256, 0);
    pq->cubefreelist = RwFreeListCreate(sizeof(OctNode), 64, 4);
    pq->root = CreateCube(pq->cubefreelist);

    return TRUE;
}

static void DeleteOctTree(rwPalQuant *pq, OctNode *root, int depth)
{
    int i;

    if (root)
    {
        if (depth > 0)
        {
            for (i = 0; i < 16; i++)
                DeleteOctTree(pq, root->Branch.dir[i], depth - 1);
        }
        RwFreeListFree(pq->cubefreelist, root);
    }
}

void _rwPalQuantTerm(rwPalQuant *pq)
{
    DeleteOctTree(pq, pq->root, 5);
    pq->root = NULL;
    RwFreeListDestroy(pq->cubefreelist);
    RwFree(pq->Mvv);
    RwFree(pq->Mcube);
}
