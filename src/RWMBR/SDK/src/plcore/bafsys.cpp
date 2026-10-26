#include "bafsys.h"
#include "balibtyp.h"
#include "../../../../OSWrapper/OS_BASE/OS/OSFile.h"

#include <stdio.h>
#include <string.h>

RwFileFunctions *RwOsGetFileInterface()
{
    return &RWSRCGLOBAL(fileFuncs);
}

static RwBool rwfexist(const RwChar *name)
{
    void *handle;
    RwBool fileExists;

    handle = RWSRCGLOBAL(fileFuncs).rwfopen(name, "rb");
    fileExists = (handle != NULL);
    if (handle)
    {
        RWSRCGLOBAL(fileFuncs).rwfclose(handle);
    }

    return fileExists;
}

#include "es2bafsys.inl"

RwBool _rwFileSystemOpen()
{
    RwFileFunctions *fileFunctions = &RWSRCGLOBAL(fileFuncs);

    fileFunctions->rwfexist = rwfexist;
    fileFunctions->rwfopen = rwES2fopen;
    fileFunctions->rwfclose = _rwES2fclose;
    fileFunctions->rwfread = _rwES2fread;
    fileFunctions->rwfwrite = _rwES2fwrite;
    fileFunctions->rwfgets = _rwES2fgets;
    fileFunctions->rwfputs = _rwES2fputs;
    fileFunctions->rwfeof = _rwES2feof;
    fileFunctions->rwfseek = _rwES2fseek;
    fileFunctions->rwfflush = _rwES2fflush;
    fileFunctions->rwftell = _rwES2ftell;

    return TRUE;
}

void _rwFileSystemClose()
{
}
