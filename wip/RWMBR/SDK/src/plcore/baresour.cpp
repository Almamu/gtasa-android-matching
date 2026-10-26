// Not matching yet: 7 of 9 functions match.
// - RwResourcesSetArenaSize: 4 bytes long; the prologue and the two inlined RwResourcesFreeResEntry copies (free list,
//   then used list) are scheduled differently from the original's.
// - RwResourcesAllocateResEntry: same size; register allocation from the prologue on (the original keeps size in r8
//   and loads the engine pointer and module offset before saving the arguments).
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
    resourcesModule.globalsOffset = offset;

    if (!ResourcesInit(&RWRESOURCESGLOBAL(res), RWSRCGLOBAL(resArenaInitSize)))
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

    // FAKEMATCH (#487): RwFree in both branches; written once after the if, the if path doesn't reuse its GOT load of
    // RwEngineInstance (4 bytes less, here and in the inlined copies)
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

    while ((RWRESOURCESGLOBAL(res.currentSize) + size) > RWRESOURCESGLOBAL(res.maxSize))
    {
        RwLinkList *list = RWRESOURCESGLOBAL(res.freeEntries);
        RwLLLink *cur = rwLinkListGetLastLLLink(list);

        if (cur != rwLinkListGetTerminator(list))
        {
            RwResourcesFreeResEntry(rwLLLinkGetData(cur, RwResEntry, link));
        }
        else
        {
            list = RWRESOURCESGLOBAL(res.usedEntries);
            cur = rwLinkListGetLastLLLink(list);

            if (cur == rwLinkListGetTerminator(list))
            {
                if (ownerRef)
                {
                    *ownerRef = NULL;
                }

                RWERROR((E_RW_INSUFFICIENTRESOURCES, size));
                return NULL;
            }

            entry = rwLLLinkGetData(cur, RwResEntry, link);
            RWRESOURCESGLOBAL(res.reusageSize) += entry->size;
            RwResourcesFreeResEntry(entry);
        }
    }

    entry = (RwResEntry *)RwMalloc(sizeof(RwResEntry) + size, 0);
    if (!entry)
    {
        RWERROR((E_RW_NOMEM, sizeof(RwResEntry) + size));
        return NULL;
    }

    rwLinkListAddLLLink(RWRESOURCESGLOBAL(res.usedEntries), &entry->link);
    entry->size = size;
    entry->owner = owner;
    entry->ownerRef = ownerRef;
    entry->destroyNotify = destroyNotify;
    RWRESOURCESGLOBAL(res.currentSize) += size;

    if (ownerRef)
    {
        *ownerRef = entry;
    }

    return entry;
}

RwBool RwResourcesSetArenaSize(RwUInt32 size)
{
    if (!resourcesModule.numInstances)
    {
        RWSRCGLOBAL(resArenaInitSize) = size;
        return TRUE;
    }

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
