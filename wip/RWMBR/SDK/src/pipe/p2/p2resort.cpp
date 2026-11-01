// Not matching yet: 1 of 2 functions match.
// - _rx_rxRadixExchangeSort: 966 bytes against 942. _repartition's part matched register for register at one
//   point (with the min-key search as a guarded for loop); the do-while-shaped min-key search (`for (;;)` with
//   `if (i == 0) break`) reproduces the original's umin(n - 1, 4) - 1 start but changes the allocation of the rest.
//   The insertion sort's outer loop tests the count at the end (`subs; bne`), as written here. SWAPELEMENTS's
//   body is now the one _rxSelectionSort's DWARF and code fix (t1 = *_r first, _l given the first argument);
//   check each call's arguments against the DWARF locations of _l and _r.
#include "p2resort.h"

#include <stddef.h>

#define KEY(_p) (*(RwUInt32 *)((_p) + elementKeyOffset))

#define SWAPELEMENTS(_a, _b, _size) \
    { \
        RwUInt8 *_l = (_a); \
        RwUInt8 *_r = (_b); \
        RwUInt32 _elementSize = (_size); \
\
        while (_elementSize >= sizeof(RwUInt32)) \
        { \
            RwUInt32 t1, t0; \
\
            t1 = *(RwUInt32 *)_r; \
            t0 = *(RwUInt32 *)_l; \
            *(RwUInt32 *)_r = t0; \
            *(RwUInt32 *)_l = t1; \
            _l += sizeof(RwUInt32); \
            _r += sizeof(RwUInt32); \
            _elementSize -= sizeof(RwUInt32); \
        } \
    }

static RwUInt32 _msbitpos(RwUInt32 un)
{
    {
        RwUInt32 pos = 0;

        while (un >>= 1)
        {
            pos++;
        }

        return pos;
    }
}

typedef struct tagStackEntry StackEntry;
struct tagStackEntry
{
    RwUInt8 *l;
    RwUInt8 *r;
    RwUInt32 bit;
};

static void _repartition(RwUInt8 *l, RwUInt8 *r, RwUInt32 elementSize, RwUInt32 elementKeyOffset,
                         RwUInt32 partitioningBit)
{
    StackEntry stack[32], *stackptr;

    stack[0].l = l;
    stack[0].r = r;
    stack[0].bit = partitioningBit;
    stackptr = &stack[1];

    do
    {
        stackptr--;
        l = stackptr->l;
        r = stackptr->r;
        partitioningBit = stackptr->bit;

        {
            RwUInt8 *savel, *saver;

            savel = l;

            for (;;)
            {
                saver = r;

                for (;;)
                {
                    while (!(KEY(l) & partitioningBit))
                    {
                        l += elementSize;

                        if (l > r)
                        {
                            goto partitioned;
                        }
                    }

                    while (KEY(r) & partitioningBit)
                    {
                        r -= elementSize;

                        if (l > r)
                        {
                            goto partitioned;
                        }
                    }

                    SWAPELEMENTS(r, l, elementSize);

                    l += elementSize;
                    r -= elementSize;

                    if (l > r)
                    {
                        break;
                    }
                }

            partitioned:
                partitioningBit >>= 1;

                if (!partitioningBit)
                {
                    break;
                }

                {
                    RwUInt8 *defer_l = r + elementSize;

                    if (saver >= defer_l + 5 * elementSize)
                    {
                        stackptr->l = defer_l;
                        stackptr->r = saver;
                        stackptr->bit = partitioningBit;
                        stackptr++;
                    }
                }

                r = l - elementSize;
                l = savel;

                if (r < savel + 5 * elementSize)
                {
                    break;
                }
            }
        }
    } while (stackptr != stack);
}

static void _insertionsort(RwUInt8 *elements, RwUInt32 numElements, RwUInt32 elementSize, RwUInt32 elementKeyOffset)
{
    for (; numElements > 0; numElements--)
    {
        RwUInt32 keyToPlace;
        RwUInt8 *p;

        elements += elementSize;
        keyToPlace = KEY(elements);

        p = elements;

        while (KEY(p - elementSize) > keyToPlace)
        {
            SWAPELEMENTS(p, p - elementSize, elementSize);
            p -= elementSize;
        }
    }
}

void _rx_rxRadixExchangeSort(void *elements, RwUInt32 numElements, RwUInt32 elementSize, RwUInt32 elementKeyOffset,
                             RwUInt32 keyLo, RwUInt32 keyHi)
{
    if (elements == NULL || elementKeyOffset + sizeof(RwUInt32) > elementSize || keyLo >= keyHi)
    {
        return;
    }

    if (numElements >= 6)
    {
        _repartition((RwUInt8 *)elements, (RwUInt8 *)elements + (numElements - 1) * elementSize, elementSize,
                     elementKeyOffset, 1 << _msbitpos(keyHi));
    }

    if (numElements >= 2)
    {
        RwUInt32 i;
        RwUInt32 minKeyIndex, minKey;

        minKeyIndex = numElements - 1;
        if (minKeyIndex > 4)
        {
            minKeyIndex = 4;
        }

        minKey = KEY((RwUInt8 *)elements + minKeyIndex * elementSize);

        i = minKeyIndex - 1;

        for (;;)
        {
            RwUInt32 key = KEY((RwUInt8 *)elements + i * elementSize);

            if (key < minKey)
            {
                minKey = key;
                minKeyIndex = i;
            }

            if (i == 0)
            {
                break;
            }

            i--;
        }

        if (minKeyIndex != 0)
        {
            SWAPELEMENTS((RwUInt8 *)elements + minKeyIndex * elementSize, (RwUInt8 *)elements, elementSize);
        }

        _insertionsort((RwUInt8 *)elements, numElements - 1, elementSize, elementKeyOffset);
    }
}

void _rxSelectionSort(void *elements, RwUInt32 numElements, RwUInt32 elementSize, RwUInt32 elementKeyOffset,
                      RwUInt32 keyLo, RwUInt32 keyHi)
{
    if (elements == NULL || elementKeyOffset + sizeof(RwUInt32) > elementSize || keyLo >= keyHi || numElements < 2)
    {
        return;
    }

    {
        RwUInt8 *elem = (RwUInt8 *)elements;

        do
        {
            RwUInt32 minKey = *(RwUInt32 *)(elem + elementKeyOffset);
            RwUInt8 *minKeyPtr = NULL;
            RwUInt8 *scan = elem;
            RwUInt32 n;

            // FAKEMATCH: `n < numElements - 1` fits the line table's column for `-` (41), but makes IndVarSimplify
            // add an IV for numElements - 1 (298 bytes); `!=` needs no LFTR and gives the original's code (#1023).
            for (n = 0; n != numElements - 1; n++)
            {
                RwUInt32 key;

                scan += elementSize;
                key = *(RwUInt32 *)(scan + elementKeyOffset);

                if (key < minKey)
                {
                    minKey = key;
                    minKeyPtr = scan;
                }
            }

            if (minKeyPtr)
            {
                SWAPELEMENTS(minKeyPtr, elem, elementSize);
            }
        } while (elem += elementSize, --numElements);
    }
}
