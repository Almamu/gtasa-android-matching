#include "baresour.h"
#include "baerr.h"
#include "rwdbgerr.h"

#include <stddef.h>

// RenderWare's (not in the DWARF)
#define rwLinkListGetLastLLLink(list) ((list)->link.prev)
#define rwLinkListEmpty(list) (((list)->link.next) == (&(list)->link))

RwModuleInfo resourcesModule;

static rwResources *ResourcesInit(rwResources *res, RwUInt32 size)
{
    res->maxSize = size;
    rwLinkListInitialize(&res->entriesA);
    rwLinkListInitialize(&res->entriesB);
    res->freeEntries = &res->entriesB;
    res->usedEntries = &res->entriesA;
    res->currentSize = 0;
    res->reusageSize = 0;

    return res;
}

void *_rwResourcesOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    RwUInt32 arenaSize;

    resourcesModule.globalsOffset = offset;

    arenaSize = RWSRCGLOBAL(resArenaInitSize);

    if (!ResourcesInit(&RWRESOURCESGLOBAL(res), arenaSize))
    {
        return NULL;
    }

    resourcesModule.numInstances++;

    return instance;
}

void *_rwResourcesClose(void *instance, RwInt32 offset, RwInt32 size)
{
    RwResourcesEmptyArena();

    resourcesModule.numInstances--;

    return instance;
}

RwBool RwResourcesFreeResEntry(RwResEntry *entry)
{
    if (entry->destroyNotify)
    {
        entry->destroyNotify(entry);
    }

    if (entry->ownerRef)
    {
        *entry->ownerRef = NULL;
    }

    // RwFree in both branches, as in the original: its line table has the two calls on different lines (233 and 246)
    // and the shared blx at line 0, the mark of BranchFolding merging two copies' tails
    if (entry->link.next)
    {
        rwLinkListRemoveLLLink(&entry->link);
        RWRESOURCESGLOBAL(res.currentSize) -= entry->size;
        RwFree(entry);
    }
    else
    {
        RwFree(entry);
    }

    return TRUE;
}

void _rwResourcesPurge()
{
    RwLinkList *freeList = RWRESOURCESGLOBAL(res.freeEntries);
    RwLinkList *usedList = RWRESOURCESGLOBAL(res.usedEntries);

    if (!rwLinkListEmpty(freeList))
    {
        RwLLLink *first = freeList->link.next;
        RwLLLink *last;

        if (rwLinkListEmpty(usedList))
        {
            usedList->link.next = first;
            first->prev = &usedList->link;
            last = freeList->link.prev;
            usedList->link.prev = last;
            last->next = &usedList->link;
        }
        else
        {
            RwLLLink *usedLast = usedList->link.prev;

            usedLast->next = first;
            first->prev = usedLast;
            last = freeList->link.prev;
            last->next = &usedList->link;
            usedList->link.prev = last;
        }

        rwLinkListInitialize(freeList);
    }

    RWRESOURCESGLOBAL(res.usedEntries) = freeList;
    RWRESOURCESGLOBAL(res.freeEntries) = usedList;
    RWRESOURCESGLOBAL(res.reusageSize) = 0;
}

RwResEntry *RwResourcesAllocateResEntry(void *owner, RwResEntry **ownerRef, RwInt32 size,
                                        RwResEntryDestroyNotify destroyNotify)
{
    RwResEntry *entry;
    RwBool exhaustedOptions = FALSE;

    while (!exhaustedOptions)
    {
        RwLLLink *end, *cur;

        // FAKEMATCH: the scope and its unused local aren't in the original's DWARF (#1304). The original's loop
        // body recomputes the globals' base (engine + offset) from the engine pointer and offset kept in two registers
        // instead of carrying the test's base across the latch: its free-list code was reached through a block with
        // several predecessors, so neither EarlyCSE run reused the test's loads there and GVN only merged them into
        // phis after LoopRotate. A scope with a local around the test and the allocation gives that: the returns and
        // the scope's normal exit meet in a cleanup dispatch that JumpThreading only removes after the second EarlyCSE
        {
            RwBool cleanupScope;

            if ((RWRESOURCESGLOBAL(res.currentSize) + size) <= RWRESOURCESGLOBAL(res.maxSize))
            {
                entry = (RwResEntry *)RwMalloc(sizeof(RwResEntry) + size, 0);
                if (!entry)
                {
                    RWERROR((E_RW_NOMEM, sizeof(RwResEntry) + size));
                    return NULL;
                }

                rwLinkListAddLLLink(RWRESOURCESGLOBAL(res.usedEntries), &entry->link);
                entry->owner = owner;
                entry->size = size;
                entry->ownerRef = ownerRef;
                entry->destroyNotify = destroyNotify;
                RWRESOURCESGLOBAL(res.currentSize) += size;

                if (ownerRef)
                {
                    *ownerRef = entry;
                }

                return entry;
            }
        }

        cur = rwLinkListGetLastLLLink(RWRESOURCESGLOBAL(res.freeEntries));
        end = rwLinkListGetTerminator(RWRESOURCESGLOBAL(res.freeEntries));
        if (cur != end)
        {
            RwResourcesFreeResEntry(rwLLLinkGetData(cur, RwResEntry, link));
        }
        else
        {
            cur = rwLinkListGetLastLLLink(RWRESOURCESGLOBAL(res.usedEntries));
            end = rwLinkListGetTerminator(RWRESOURCESGLOBAL(res.usedEntries));
            if (cur != end)
            {
                entry = rwLLLinkGetData(cur, RwResEntry, link);
                RWRESOURCESGLOBAL(res.reusageSize) += entry->size;
                RwResourcesFreeResEntry(entry);
            }
            else
            {
                exhaustedOptions = TRUE;
            }
        }
    }

    if (ownerRef)
    {
        *ownerRef = NULL;
    }

    RWERROR((E_RW_INSUFFICIENTRESOURCES, size));
    return NULL;
}

RwBool RwResourcesSetArenaSize(RwUInt32 size)
{
    if (resourcesModule.numInstances)
    {
        rwResources *res = &RWRESOURCESGLOBAL(res);

        res->maxSize = size;

        while (res->currentSize > res->maxSize)
        {
            RwLinkList *list = res->freeEntries;
            RwLLLink *cur = rwLinkListGetLastLLLink(list);

            if (cur != rwLinkListGetTerminator(list))
            {
                RwResourcesFreeResEntry(rwLLLinkGetData(cur, RwResEntry, link));
            }
            else
            {
                list = res->usedEntries;
                cur = rwLinkListGetLastLLLink(list);

                if (cur == rwLinkListGetTerminator(list))
                {
                    return FALSE;
                }

                RwResourcesFreeResEntry(rwLLLinkGetData(cur, RwResEntry, link));
            }
        }
    }

    else
    {
        RWSRCGLOBAL(resArenaInitSize) = size;
    }

    return TRUE;
}

RwInt32 RwResourcesGetArenaSize()
{
    return RWRESOURCESGLOBAL(res.maxSize);
}

RwInt32 RwResourcesGetArenaUsage()
{
    RwInt32 usage = RWRESOURCESGLOBAL(res.reusageSize);
    RwLinkList *list = RWRESOURCESGLOBAL(res.usedEntries);
    RwLLLink *cur = rwLinkListGetFirstLLLink(list);

    while (cur != rwLinkListGetTerminator(list))
    {
        usage += rwLLLinkGetData(cur, RwResEntry, link)->size;
        cur = rwLLLinkGetNext(cur);
    }

    return usage;
}

RwBool RwResourcesEmptyArena()
{
    RwLLLink *cur, *end;

    rwLinkListGetLastLLLink(&RWRESOURCESGLOBAL(res.entriesA))->next =
        rwLinkListGetFirstLLLink(&RWRESOURCESGLOBAL(res.entriesB));

    cur = rwLinkListGetFirstLLLink(&RWRESOURCESGLOBAL(res.entriesA));
    end = rwLinkListGetTerminator(&RWRESOURCESGLOBAL(res.entriesB));

    while (cur != end)
    {
        RwResEntry *entry = rwLLLinkGetData(cur, RwResEntry, link);

        cur = rwLLLinkGetNext(cur);
        RwResourcesFreeResEntry(entry);
    }

    rwLinkListInitialize(&RWRESOURCESGLOBAL(res.entriesA));
    rwLinkListInitialize(&RWRESOURCESGLOBAL(res.entriesB));
    RWRESOURCESGLOBAL(res.reusageSize) = 0;

    return TRUE;
}
