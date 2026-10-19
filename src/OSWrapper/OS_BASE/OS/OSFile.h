// Partial: declarations are added as decompiled units need them.
#pragma once

typedef void *OSFile;

typedef enum
{
    OSFE_NoError,
    OSFE_FileNotFound,
    OSFE_EndOfFile,
    OSFE_UnknownError,
    OSFE_IOPending,
    OSFE_IOStillInProgress,
    OSFE_MAX,
} OSFileError;

// defined in OS_AND/ANDFile.cpp
OSFileError OS_FileRead(OSFile file, void *buffer, int numBytes);
