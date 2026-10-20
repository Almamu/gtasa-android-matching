#pragma once

#include "IOPAudioRPC.h"
#include "../../OSWrapper/OS_BASE/LIB/LIBArray.h"
#include "../../OSWrapper/arch64define.h"

class CAEDataStream;
class ZIPFile;

typedef struct
{
    char BaseFilename[9];
    unsigned int FileLSN;
} tStreamPackFile;

typedef struct
{
    unsigned char PackFile;
    unsigned int FileOffset;
    unsigned int NumBytes;
} tTrackLookup;

typedef struct
{
    unsigned int NumBytes;
    unsigned short Frequency;
    short Headroom;
} tStream;

struct tTrackHeader
{
    tBeatInfoBeat BeatInfoList[1000];
    tStream Streams[8];
    short NumStreams;
};

class CAEMP3TrackLoader
{
    bool m_bInitialised;
    unsigned int m_numTracks;
    unsigned int m_numPacks;
    tTrackLookup *m_pTrackLookupTable;
    tStreamPackFile *m_pStreamPackTable;
    u_native headerFile;
    OSArray<ZIPFile *> zipFiles;

public:
    CAEMP3TrackLoader();
    ~CAEMP3TrackLoader();
    CAEDataStream *GetDataStream(unsigned int TrackID);
    bool Initialise();

private:
    bool LoadTrackLookupTable();
    bool LoadStreamPackTable();
};
