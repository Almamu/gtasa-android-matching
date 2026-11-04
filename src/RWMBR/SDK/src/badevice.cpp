#include "plcore/badevice.h"
#include <string.h>
#include "baframe.h"
#include "baimage.h"
#include "baraster.h"
#include "batextur.h"
#include "bacamera.h"
#include "../driver/mbr/baintogl.h"
#include "pipe/p2/baim3d.h"
#include "pipe/p2/bapipe.h"
#include "plcore/babinary.h"
#include "plcore/bacolor.h"
#include "plcore/baerr.h"
#include "plcore/bafsys.h"
#include "plcore/balibtyp.h"
#include "plcore/bamatrix.h"
#include "plcore/bamemory.h"
#include "plcore/baresour.h"
#include "plcore/bastream.h"
#include "plcore/batkreg.h"
#include "plcore/batype.h"
#include "plcore/bavector.h"
#include "plcore/rwstring.h"

// RenderWare's (not in the DWARF): the core plugin's device error
#define E_RW_DEVICEERROR 0x18

static RwUInt32 engineInstancesOpened;

static RwPluginRegistry engineTKList = {sizeof(RwGlobals), sizeof(RwGlobals), 0, 0, NULL, NULL};

void *RwEngineInstance;

static RwGlobals staticGlobals;

// the index of the highest set bit, plus one
RwInt8 _rwMsbBit[256] = {
    0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

static RwBool CorePluginAttach()
{
    RwInt32 status;

    status = RwEngineRegisterPlugin(sizeof(rwErrorGlobals), rwID_ERRORMODULE, _rwErrorOpen, _rwErrorClose);
    status |= RwEngineRegisterPlugin(sizeof(rwVectorGlobals), rwID_VECTORMODULE, _rwVectorOpen, _rwVectorClose);
    status |= RwEngineRegisterPlugin(0, rwID_COLORMODULE, _rwColorOpen, _rwColorClose);
    status |= RwEngineRegisterPlugin(sizeof(rwMatrixGlobals), rwID_MATRIXMODULE, _rwMatrixOpen, _rwMatrixClose);
    status |= RwEngineRegisterPlugin(sizeof(rwFrameGlobals), rwID_FRAMEMODULE, _rwFrameOpen, _rwFrameClose);
    status |=
        RwEngineRegisterPlugin(sizeof(rwStreamGlobals), rwID_STREAMMODULE, _rwStreamModuleOpen, _rwStreamModuleClose);
    status |= RwEngineRegisterPlugin(sizeof(rwCameraGlobals), rwID_CAMERAMODULE, _rwCameraOpen, _rwCameraClose);
    status |= RwEngineRegisterPlugin(sizeof(rwImageGlobals), rwID_IMAGEMODULE, _rwImageOpen, _rwImageClose);
    status |= RwEngineRegisterPlugin(sizeof(rwRasterGlobals), rwID_RASTERMODULE, _rwRasterOpen, _rwRasterClose);
    status |= RwEngineRegisterPlugin(sizeof(rwTextureGlobals), rwID_TEXTUREMODULE, _rwTextureOpen, _rwTextureClose);
    status |=
        RwEngineRegisterPlugin(sizeof(rwPipeGlobals), rwID_PIPEMODULE, _rwRenderPipelineOpen, _rwRenderPipelineClose);
    status |= _rwPipeAttach();
    status |= RwEngineRegisterPlugin(sizeof(rwImmediGlobals), rwID_IMMEDIATEMODULE, _rwIm3DOpen, _rwIm3DClose);
    status |=
        RwEngineRegisterPlugin(sizeof(rwResourcesGlobals), rwID_RESOURCESMODULE, _rwResourcesOpen, _rwResourcesClose);

    return status >= 0;
}

static void *MallocWrapper(RwFreeList *fl)
{
    return RwMalloc(fl->entrySize, 0);
}

static RwFreeList *FreeWrapper(RwFreeList *fl, void *pData)
{
    RwFree(pData);

    return fl;
}

static RwBool EngineOpen(RwDevice *device, RwEngineOpenParams *initParams)
{
    RwEngineInstance = RwMalloc(engineTKList.sizeOfStruct, 0);
    if (RwEngineInstance)
    {
        void *instance = RwEngineInstance;

        memcpy(instance, &staticGlobals, sizeof(RwGlobals));

        _rwDeviceSystemRequest(device, rwDEVICESYSTEMREGISTER, &((RwGlobals *)instance)->dOpenDevice,
                               &((RwGlobals *)instance)->memoryFuncs, 0);

        if (_rwDeviceSystemRequest(device, rwDEVICESYSTEMOPEN, NULL, initParams, 0))
        {
            _rwDeviceSystemRequest(device, rwDEVICESYSTEMSTANDARDS, RWSRCGLOBAL(stdFunc), NULL,
                                   sizeof(RWSRCGLOBAL(stdFunc)) / sizeof(RwStandardFunc));

            engineInstancesOpened++;

            return TRUE;
        }

        RwEngineInstance = &staticGlobals;

        memcpy(&staticGlobals, instance, sizeof(RwGlobals));

        RwFree(instance);

        return FALSE;
    }

    RWERROR((E_RW_NOMEM, engineTKList.sizeOfStruct));

    return FALSE;
}

RwBool _rwDeviceSystemRequest(RwDevice *device, RwInt32 requestID, void *pOut, void *pInOut, RwInt32 numIn)
{
    RwBool result;

    result = device->fpSystem(requestID, pOut, pInOut, numIn);
    if (result)
    {
        return result;
    }

    switch (requestID)
    {
    case rwDEVICESYSTEMGETNUMSUBSYSTEMS:
        *(RwInt32 *)pOut = 1;
        return TRUE;

    case rwDEVICESYSTEMGETSUBSYSTEMINFO:
        result = (numIn == 0);
        if (numIn == 0)
        {
            rwstrcpy(((RwSubSystemInfo *)pOut)->name, "Only rendering sub system");
        }
        break;

    case rwDEVICESYSTEMGETCURRENTSUBSYSTEM:
        *(RwInt32 *)pOut = 0;
        return TRUE;

    case rwDEVICESYSTEMSETSUBSYSTEM:
        result = (numIn == 0);
        break;

    case rwDEVICESYSTEMFINALIZESTART:
    case rwDEVICESYSTEMINITIATESTOP:
        return TRUE;

    default:
        result = FALSE;
        break;
    }

    if (result)
    {
        return TRUE;
    }

    RWERROR((E_RW_DEVICEERROR, requestID));

    return FALSE;
}

RwUInt32 _rwGetNumEngineInstances()
{
    return engineInstancesOpened;
}

RwInt32 RwEngineGetVersion()
{
    return rwLIBRARYCURRENTVERSION;
}

RwInt32 RwEngineRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor initCB,
                               RwPluginObjectDestructor termCB)
{
    RwInt32 plug;

    plug = _rwPluginRegistryAddPlugin(&engineTKList, size, pluginID, initCB, termCB, NULL);

    return plug;
}

RwInt32 RwEngineGetPluginOffset(RwUInt32 pluginID)
{
    RwInt32 offset;

    offset = _rwPluginRegistryGetPluginOffset(&engineTKList, pluginID);

    return offset;
}

RwInt32 RwEngineGetNumSubSystems()
{
    RwInt32 numSubSystems = 1;

    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMGETNUMSUBSYSTEMS, &numSubSystems, NULL, 0))
    {
        return -1;
    }

    return numSubSystems;
}

RwSubSystemInfo *RwEngineGetSubSystemInfo(RwSubSystemInfo *subSystemInfo, RwInt32 subSystemIndex)
{
    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMGETSUBSYSTEMINFO, subSystemInfo, NULL,
                                subSystemIndex))
    {
        return NULL;
    }

    return subSystemInfo;
}

RwInt32 RwEngineGetCurrentSubSystem()
{
    RwInt32 subSystemIndex;

    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMGETCURRENTSUBSYSTEM, &subSystemIndex, NULL, 0))
    {
        return -1;
    }

    return subSystemIndex;
}

RwBool RwEngineSetSubSystem(RwInt32 subSystemIndex)
{
    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMSETSUBSYSTEM, NULL, NULL, subSystemIndex))
    {
        return FALSE;
    }

    return TRUE;
}

RwInt32 RwEngineGetNumVideoModes()
{
    RwInt32 numVideoModes;

    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMGETNUMMODES, &numVideoModes, NULL, 0))
    {
        return -1;
    }

    return numVideoModes;
}

RwVideoMode *RwEngineGetVideoModeInfo(RwVideoMode *modeinfo, RwInt32 modeIndex)
{
    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMGETMODEINFO, modeinfo, NULL, modeIndex))
    {
        return NULL;
    }

    return modeinfo;
}

RwInt32 RwEngineGetCurrentVideoMode()
{
    RwInt32 videoMode;

    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMGETMODE, &videoMode, NULL, 0))
    {
        return -1;
    }

    return videoMode;
}

RwBool RwEngineSetVideoMode(RwInt32 modeIndex)
{
    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMUSEMODE, NULL, NULL, modeIndex))
    {
        return FALSE;
    }

    return TRUE;
}

RwInt32 RwEngineGetTextureMemorySize()
{
    RwInt32 textureMemSize;

    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMGETTEXMEMSIZE, &textureMemSize, NULL, 0))
    {
        return -1;
    }

    return textureMemSize;
}

RwInt32 RwEngineGetMaxTextureSize()
{
    RwInt32 maxTextureSize;

    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMGETMAXTEXTURESIZE, &maxTextureSize, NULL, 0))
    {
        return -1;
    }

    return maxTextureSize;
}

RwBool RwEngineSetFocus(RwBool enable)
{
    if (!_rwDeviceSystemRequest(&RWSRCGLOBAL(dOpenDevice), rwDEVICESYSTEMFOCUS, NULL, NULL, enable))
    {
        return FALSE;
    }

    return TRUE;
}

RwMetrics *RwEngineGetMetrics()
{
    return RWSRCGLOBAL(metrics);
}

RwBool RwEngineStop()
{
    RwDevice *device = &RWSRCGLOBAL(dOpenDevice);
    RwBool result;

    _rwDeviceSystemRequest(device, rwDEVICESYSTEMINITIATESTOP, NULL, NULL, 0);

    _rwPluginRegistryDeInitObject(&engineTKList, RwEngineInstance);

    result = _rwDeviceSystemRequest(device, rwDEVICESYSTEMSTOP, NULL, NULL, 0);
    if (result)
    {
        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSOPENED;
    }

    return result;
}

RwBool RwEngineStart()
{
    RwDevice *device = &RWSRCGLOBAL(dOpenDevice);

    if (_rwDeviceSystemRequest(device, rwDEVICESYSTEMSTART, NULL, NULL, 0))
    {
        if (_rwPluginRegistryInitObject(&engineTKList, RwEngineInstance))
        {
            RwImageSetGamma(RWSRCGLOBAL(dOpenDevice).gammaCorrection);

            _rwDeviceSystemRequest(device, rwDEVICESYSTEMFINALIZESTART, NULL, NULL, 0);

            RWSRCGLOBAL(engineStatus) = rwENGINESTATUSSTARTED;

            return TRUE;
        }

        _rwDeviceSystemRequest(device, rwDEVICESYSTEMSTOP, NULL, NULL, 0);
    }

    return FALSE;
}

RwBool RwEngineClose()
{
    RwBool result;
    RwDevice *target = &RWSRCGLOBAL(dOpenDevice);

    result = _rwDeviceSystemRequest(target, rwDEVICESYSTEMCLOSE, NULL, NULL, 0);
    if (result)
    {
        void *instance = RwEngineInstance;

        RwEngineInstance = &staticGlobals;

        memcpy(&staticGlobals, instance, sizeof(RwGlobals));

        RwFree(instance);

        engineInstancesOpened--;
        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSINITED;
    }

    return result;
}

RwBool RwEngineOpen(RwEngineOpenParams *initParams)
{
    RwDevice *device;
    RwBool result;

    if (!RwEngineInstance)
    {
        RwEngineInstance = &staticGlobals;
    }

    if (RWSRCGLOBAL(engineStatus) != rwENGINESTATUSINITED)
    {
        RWERROR((E_RW_BADENGINESTATE));
        return FALSE;
    }

    if (!initParams)
    {
        RWERROR((E_RW_NULLP));
        return FALSE;
    }

    device = _rwDeviceGetHandle();

    result = (device != NULL);
    if (result)
    {
        result = EngineOpen(device, initParams);
        if (result)
        {
            RWSRCGLOBAL(engineStatus) = rwENGINESTATUSOPENED;
        }
    }

    return result;
}

RwBool RwEngineTerm()
{
    RwBool result = (engineInstancesOpened == 0);

    if (result)
    {
        _rwPluginRegistryClose();
        _rwFileSystemClose();
        _rwMemoryClose();

        RWSRCGLOBAL(engineStatus) = rwENGINESTATUSIDLE;
    }

    return result;
}

RwBool RwEngineInit(const RwMemoryFunctions *memFuncs, RwUInt32 initFlags, RwUInt32 resArenaSize)
{
    RwEngineInstance = &staticGlobals;

    if (initFlags & rwENGINEINITNOFREELISTS)
    {
        RWSRCGLOBAL(memoryAlloc) = MallocWrapper;
        RWSRCGLOBAL(memoryFree) = FreeWrapper;
        _rwFreeListEnable(FALSE);
    }
    else
    {
        RWSRCGLOBAL(memoryAlloc) = _rwFreeListAllocReal;
        RWSRCGLOBAL(memoryFree) = _rwFreeListFreeReal;
        _rwFreeListEnable(TRUE);
    }

    RWSRCGLOBAL(resArenaInitSize) = resArenaSize;

    if (RWSRCGLOBAL(engineStatus) != rwENGINESTATUSIDLE)
    {
        return FALSE;
    }

    if (_rwStringOpen())
    {
        if (_rwMemoryOpen(memFuncs))
        {
            if (_rwFileSystemOpen())
            {
                if (_rwPluginRegistryOpen())
                {
                    if (CorePluginAttach())
                    {
                        RwBool result = _rwDeviceRegisterPlugin();

                        if (result)
                        {
                            RWSRCGLOBAL(engineStatus) = rwENGINESTATUSINITED;
                            return result;
                        }
                    }

                    _rwPluginRegistryClose();
                }

                _rwFileSystemClose();
            }

            _rwMemoryClose();
        }

        _rwStringClose();
    }

    return FALSE;
}
