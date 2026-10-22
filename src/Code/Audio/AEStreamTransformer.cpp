#include "AEStreamTransformer.h"

void CAEStreamTransformer::Initialise()
{
    unsigned char temp[16] = {0xea, 0x3a, 0xc4, 0xa1, 0x9a, 0xa8, 0x14, 0xf3,
                              0x48, 0xb0, 0xd7, 0x23, 0x9d, 0xe8, 0xff, 0xf1};

    // FAKEMATCH: a plain `key[i] = temp[i]` loop becomes a memcpy from the initialiser's constant global (a load from
    // .rodata); the original stores the 16 bytes as one vector constant from the literal pool, which this unrolled
    // copy reproduces. The DWARF has one loop (`int i`, line 18) with a one-line body (line 20).
    for (int i = 0; i < 16; i += 4)
    {
        key[i] = temp[i];
        key[i + 1] = temp[i + 1];
        key[i + 2] = temp[i + 2];
        key[i + 3] = temp[i + 3];
    }
}

void CAEStreamTransformer::TransformBuffer(void *buffer, unsigned long bufferSize, unsigned long virtualOffset)
{
    unsigned long offset = virtualOffset;
    for (unsigned long i = 0; i < bufferSize; i++)
    {
        ((unsigned char *)buffer)[i] ^= key[offset & 0xf];
        offset++;
    }
}
