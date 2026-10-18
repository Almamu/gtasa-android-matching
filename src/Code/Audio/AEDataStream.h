// Partial: declarations are added as decompiled units need them.
#pragma once

#include <stddef.h>
#include "../../OSWrapper/OS_BASE/OS/OSFile.h"

struct tTrackHeader;

class CAEDataStream
{
    tTrackHeader *m_pHeader;
    OSFile m_File;
    char *m_pFileName;
    bool m_bInitialised;
    unsigned int m_cur;
    unsigned int m_start;
    unsigned int m_size;
    int m_ID;
    bool m_bEncrypted;
    long m_cRefs;

public:
    CAEDataStream(int, char *, int, int, bool);
    ~CAEDataStream();
    bool Initialise();
    tTrackHeader *GetHeader() { return m_pHeader; }
};
