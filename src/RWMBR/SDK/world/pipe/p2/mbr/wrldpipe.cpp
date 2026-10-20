#include "wrldpipe.h"
#include "nodeOpenGLAtomicAllInOne.h"
#include "nodeOpenGLWorldSectorAllInOne.h"
#include "opengllights.h"
#include "../bapipew.h"
#include "../../../../src/pipe/p2/bapipe.h"
#include "../../../../src/pipe/p2/p2define.h"

RwBool _rxWorldDevicePluginAttach()
{
    return _rpOpenGLLightPluginAttach();
}

RwBool _rpCreatePlatformMaterialPipelines()
{
    return TRUE;
}

void _rpDestroyPlatformMaterialPipelines()
{
}

RwBool _rpCreatePlatformWorldSectorPipelines()
{
    RxPipeline *pipe;

    pipe = RxPipelineCreate();

    if (pipe)
    {
        RxLockedPipe *lpipe;

        pipe->pluginId = rwID_WORLDPLUGIN;

        if (NULL != (lpipe = RxPipelineLock(pipe)))
        {
            lpipe = RxLockedPipeAddFragment(lpipe, NULL, RxNodeDefinitionGetOpenGLWorldSectorAllInOne(), NULL);

            lpipe = RxLockedPipeUnlock(lpipe);

            if (lpipe)
            {
                RXPIPELINEGLOBAL(platformWorldSectorPipeline) = pipe;
                RpWorldSetDefaultSectorPipeline(pipe);

                return TRUE;
            }
        }

        _rxPipelineDestroy(pipe);
    }

    return FALSE;
}

void _rpDestroyPlatformWorldSectorPipelines()
{
    RpWorldSetDefaultSectorPipeline(NULL);

    if (RXPIPELINEGLOBAL(platformWorldSectorPipeline))
    {
        _rxPipelineDestroy(RXPIPELINEGLOBAL(platformWorldSectorPipeline));
        RXPIPELINEGLOBAL(platformWorldSectorPipeline) = NULL;
    }
}

RwBool _rpCreatePlatformAtomicPipelines()
{
    RxPipeline *pipe;

    pipe = RxPipelineCreate();

    if (pipe)
    {
        RxLockedPipe *lpipe;

        pipe->pluginId = rwID_WORLDPLUGIN;

        if (NULL != (lpipe = RxPipelineLock(pipe)))
        {
            lpipe = RxLockedPipeAddFragment(lpipe, NULL, RxNodeDefinitionGetOpenGLAtomicAllInOne(), NULL);

            lpipe = RxLockedPipeUnlock(lpipe);

            if (lpipe)
            {
                RXPIPELINEGLOBAL(platformAtomicPipeline) = pipe;
                RpAtomicSetDefaultPipeline(pipe);

                if (_rwOpenGLLightsOpen())
                    return TRUE;
            }
        }

        _rxPipelineDestroy(pipe);
    }

    return FALSE;
}

void _rpDestroyPlatformAtomicPipelines()
{
    RpAtomicSetDefaultPipeline(NULL);

    if (RXPIPELINEGLOBAL(platformAtomicPipeline))
    {
        _rxPipelineDestroy(RXPIPELINEGLOBAL(platformAtomicPipeline));
        RXPIPELINEGLOBAL(platformAtomicPipeline) = NULL;
    }

    _rwOpenGLLightsClose();
}
