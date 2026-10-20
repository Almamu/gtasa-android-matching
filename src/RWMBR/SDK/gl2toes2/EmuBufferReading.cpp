#include "stubbedgl.h"
#include "emuinternal.h"
#include "../rq/RenderQueue.h"

// Queues a command and its arguments (one line in the original; its name is unknown)
#define RQ_QUEUE5(cmd, a, b, c, d, e) \
    renderQueue->QueueCommand(cmd); \
    { \
        auto send = a; \
        renderQueue->QueueData(&send, sizeof(send)); \
    } \
    { \
        auto send = b; \
        renderQueue->QueueData(&send, sizeof(send)); \
    } \
    { \
        auto send = c; \
        renderQueue->QueueData(&send, sizeof(send)); \
    } \
    { \
        auto send = d; \
        renderQueue->QueueData(&send, sizeof(send)); \
    } \
    { \
        auto send = e; \
        renderQueue->QueueData(&send, sizeof(send)); \
    } \
    renderQueue->ApplyQueued();

void emu_glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid *pixels)
{
    if (emu_IsAltDrawing())
        emu_FlushAltRenderTarget();

    renderQueue->Flush();
    RQ_QUEUE5(rqReadPixels, x, y, width, height, pixels)
    renderQueue->Flush();
}
