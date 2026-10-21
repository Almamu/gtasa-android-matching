// Partial: declarations are added as decompiled units need them.
#pragma once

typedef void *OSFile;

typedef enum
{
    OSFAT_Read,
    OSFAT_Write,
    OSFAT_ReadWrite,
    OSFAT_ReadAsync,
    OSFAT_MAX,
} OSFileAccessType;

typedef enum
{
    OSFDA_Storage,
    OSFDA_User,
    OSFDA_MAX,
} OSFileDataArea;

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

typedef enum
{
    OSFA_Application,
    OSFA_DataMain,
    OSFA_DataPatch,
} OSFileArchive;

// defined in OS_AND/ANDFile.cpp
OSFileError OS_FileOpen(OSFileDataArea area, OSFile *intoFile, const char *filename, OSFileAccessType access);
OSFileError OS_FileClose(OSFile file);
OSFileError OS_FileDelete(OSFileDataArea area, const char *filename);
OSFileError OS_FileRead(OSFile file, void *buffer, int numBytes);
int OS_FileSize(OSFile file);
OSFileError OS_FileSetPosition(OSFile file, int position);
int OS_FileGetPosition(OSFile file);
OSFileError OS_FileWrite(OSFile file, const void *buffer, int numBytes);
