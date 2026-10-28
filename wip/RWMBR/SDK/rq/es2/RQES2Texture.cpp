// RQES2Texture.cpp: the whole unit is written; 33 of 34 functions match. Left:
// - RQ_Command_rqTextureMip: 476 bytes against 480. The original keeps the final `imgData != queueData` test (and
//   free) on the uncompressed (glTexImage2D) path too, as `mov r4, r8; cmp r8, r4; beq`; ours threads that path
//   straight to the return, and register allocation differs from the start (imgData in r9 rather than r8). Tried:
//   the compressed branch first (the DWARF's line order: 479, 482-516, then 519), a separate `useData` copy instead
//   of reassigning imgData (the DWARF has imgData and queueData, no third pointer).
// The data (formatTable, curActiveTexture 0xff, boundTextures all -1, backBuffer -1, curClearDepth -1.0f,
// curClearStencil -1, es2TexPool, activeTextures, currentTarget, curClearColor) isn't checked against the piece yet;
// check it with `make` once the unit moves to src/.
// Also tried (wip sweep 1): queueData = imgData before BindTexture, as the line table has it (469 before 471): no change;
//   register allocation differs from the first instruction (tex in r8, the original fp).
#include <stdlib.h>
#include "RQES2.h"
#include "../RQTexture.h"
#include "../RQRenderTarget.h"
#include "../RQVector.h"
#include "../../../../OSWrapper/OS_BASE/LIB/LIBArray.h"
#include "../../../../OSWrapper/OS_BASE/OS/OSSystem.h"

// defined in src/texdb/batexdb_runtime.cpp
bool IsLowSpecDevice();
// defined in RQES2ATCConversion.cpp
void *ATCConvertFromDXT1(int w, int h, void *data);
void *ATCConvertFromDXT1A(int w, int h, void *data);
void *ATCConvertFromDXT3(int w, int h, void *data);
void *ATCConvertFromDXT5(int w, int h, void *data);
// defined in gl2toes2
void wrapped_glCompressedTexImage2D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height,
                                    GLsizei imageSize, const void *data);

struct ES2Resource
{
    unsigned int resourceSize;
    GLuint id;
};

class ES2ResourceContainer
{
public:
    OSArray<ES2Resource> availableResources;
    int maxUnusedSize;
    int curSize;

public:
    ES2ResourceContainer(unsigned int maxSize);
    GLuint GetResource(unsigned int size);
    void PutResource(GLuint id, unsigned int size);
    void Cleanup();

protected:
    virtual void DeleteResource(GLuint) = 0;
};

class ES2TextureContainer : public ES2ResourceContainer
{
public:
    ES2TextureContainer()
        : ES2ResourceContainer(0)
    {
    }

protected:
    virtual void DeleteResource(GLuint id) { glDeleteTextures(1, &id); }
};

GLuint ES2ResourceContainer::GetResource(unsigned int size)
{
    for (unsigned int i = 0; i < availableResources.n(); i++)
    {
        if (availableResources[i].resourceSize == size)
        {
            GLuint ret = availableResources[i].id;
            curSize -= size;
            availableResources.RemoveUnordered(i);
            return ret;
        }
    }
    for (unsigned int i = 0; i < availableResources.n(); i++)
    {
        if (availableResources[i].resourceSize > size && availableResources[i].resourceSize <= size * 3 / 2)
        {
            GLuint ret = availableResources[i].id;
            curSize -= availableResources[i].resourceSize;
            availableResources.RemoveUnordered(i);
            return ret;
        }
    }
    return 0;
}

void ES2ResourceContainer::PutResource(GLuint id, unsigned int size)
{
    if (size >= maxUnusedSize / 4)
    {
        DeleteResource(id);
        return;
    }
    while (availableResources.n() && curSize + size > maxUnusedSize)
    {
        int toDelete = abs(rand()) % availableResources.n();
        curSize -= availableResources[toDelete].resourceSize;
        DeleteResource(availableResources[toDelete].id);
        availableResources.RemoveUnordered(toDelete);
    }
    curSize += size;
    ES2Resource newResource;
    newResource.resourceSize = size;
    newResource.id = id;
    availableResources.Add(newResource);
}

void ES2ResourceContainer::Cleanup()
{
    curSize = 0;
    for (unsigned int i = 0; i < availableResources.n(); i++)
        DeleteResource(availableResources[i].id);
    availableResources.Clear();
}

ES2ResourceContainer::ES2ResourceContainer(unsigned int maxSize)
    : maxUnusedSize(maxSize),
      curSize(0)
{
}

ES2TextureContainer es2TexPool;

void ES2InitTextures()
{
    es2TexPool.maxUnusedSize = IsLowSpecDevice() ? 0x100000 : 0x400000;
}

void RQ_Command_rqCleanup(char *&qData)
{
    es2TexPool.Cleanup();
}

RQTextureFormat GetES2TargetFormat(RQRenderTarget *forTarget)
{
    return forTarget->GetColorType() == TCT_RGB_565 ? TF_RGB_565 : TF_RGBA_8888;
}

class ES2Texture : public RQTexture
{
public:
    static GLuint curActiveTexture;
    static GLuint boundTextures[8];
    static GLuint activeTextures[3];
    GLuint texID;

    ES2Texture(RQTextureFormat f, unsigned int w, unsigned int h, bool mips)
        : RQTexture(f, w, h, mips),
          texID(0)
    {
    }
    ES2Texture(RQRenderTarget *forTarget, unsigned int w, unsigned int h)
        : RQTexture(GetES2TargetFormat(forTarget), w, h, false),
          texID(0)
    {
        target = forTarget;
    }
    virtual ~ES2Texture()
    {
        for (unsigned int i = 0; i < 8; i++)
        {
            if (boundTextures[i] == texID && boundTextures[i])
                BindTexture(0, i, true);
        }
        for (unsigned int i = 0; i < 3; i++)
        {
            if (activeTextures[i] == texID)
                activeTextures[i] = 0;
        }
        if (target)
            glDeleteTextures(1, &texID);
        else
            es2TexPool.PutResource(texID, GetTextureSize(width, height, format));
    }
    virtual void UploadMip(unsigned int mipLevel, const void *data)
    {
        unsigned int mipsize = GetMipSize(mipLevel);
        if (renderQueue->HasFree(mipsize + 64))
        {
            renderQueue->QueueCommand(rqTextureMip);
            {
                const ES2Texture *send = this;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = mipLevel;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = mipsize;
                renderQueue->QueueData(&send, sizeof(send));
            }
            unsigned int oldSize = mipsize;
            if (mipsize & 3)
                mipsize = (mipsize + 3) & ~3;
            renderQueue->QueueData(&mipsize, sizeof(mipsize));
            renderQueue->QueueDataAligned(data, oldSize);
            renderQueue->ApplyQueued();
        }
        else
        {
            renderQueue->QueueCommand(rqTextureMip);
            {
                const ES2Texture *send = this;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = mipLevel;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = mipsize;
                renderQueue->QueueData(&send, sizeof(send));
            }
            {
                const unsigned int send = 0;
                renderQueue->QueueData(&send, sizeof(send));
            }
            renderQueue->QueueDataAligned(&data, sizeof(data));
            renderQueue->ApplyQueued();
            renderQueue->Flush();
        }
    }
    virtual void Select(unsigned int slot)
    {
        selected[slot] = this;
        renderQueue->QueueCommand(rqSelectTexture);
        {
            const ES2Texture *send = this;
            renderQueue->QueueData(&send, sizeof(send));
        }
        {
            const unsigned int send = slot;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
    }
    static void SetActiveTextureSlot(GLuint slotID)
    {
        if (curActiveTexture != slotID)
        {
            glActiveTexture(GL_TEXTURE0 + slotID);
            curActiveTexture = slotID;
        }
    }
    static void BindTexture(GLuint id, GLuint slotID, bool force)
    {
        if (force || boundTextures[slotID] != id)
        {
            SetActiveTextureSlot(slotID);
            glBindTexture(GL_TEXTURE_2D, id);
            boundTextures[slotID] = id;
        }
    }
    static void SetActiveTexture(GLuint id, GLuint slotID) { activeTextures[slotID] = id; }
    static void BindActiveTextures()
    {
        for (int i = 0; i < 3; i++)
        {
            if (activeTextures[i])
                BindTexture(activeTextures[i], i, false);
        }
    }
};

GLuint ES2Texture::curActiveTexture = 0xff;
GLuint ES2Texture::boundTextures[8] = {(GLuint)-1, (GLuint)-1, (GLuint)-1, (GLuint)-1,
                                       (GLuint)-1, (GLuint)-1, (GLuint)-1, (GLuint)-1};
GLuint ES2Texture::activeTextures[3];

void ES2BindActiveTextures()
{
    ES2Texture::BindActiveTextures();
}

RQTexture *RQTexture::Create(RQTextureFormat f, unsigned int w, unsigned int h, bool mips)
{
    ES2Texture *ret = new ES2Texture(f, w, h, mips);
    renderQueue->QueueCommand(rqInitTexture);
    {
        const ES2Texture *send = ret;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    return ret;
}

void RQTexture::Delete(RQTexture *toDelete)
{
    for (unsigned int i = 0; i < 4; i++)
    {
        if (selected[i] == toDelete)
            selected[i] = NULL;
    }
    renderQueue->QueueCommand(rqDeleteTexture);
    {
        const ES2Texture *send = (ES2Texture *)toDelete;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
}

void RQ_Command_rqInitTexture(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    tex->texID = es2TexPool.GetResource(RQTexture::GetTextureSize(tex->GetWidth(), tex->GetHeight(), tex->GetFormat()));
    if (!tex->texID)
        glGenTextures(1, &tex->texID);
    ES2Texture::BindTexture(tex->texID, 5, true);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (RQHasCap(RQC_Aniso))
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 2.0f);
}

void RQ_Command_rqDeleteTexture(char *&qData)
{
    ES2Texture *toDelete = RQ_PopFromQueue<ES2Texture *>(qData);
    delete toDelete;
}

void RQ_Command_rqSelectTexture(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    unsigned int slot = RQ_PopFromQueue<unsigned int>(qData);
    ES2Texture::SetActiveTexture(tex->texID, slot);
}

void RQ_Command_rqTextureMipMode(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    RQMipMode mode = (RQMipMode)RQ_PopFromQueue<unsigned int>(qData);
    ES2Texture::BindTexture(tex->texID, 5, true);
    switch (mode)
    {
    case MM_None:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        break;
    case MM_NearestLinear:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        break;
    case MM_LinearLinear:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        break;
    }
}

void RQ_Command_rqTextureAniso(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    RQAnisoMode anisoMode = (RQAnisoMode)RQ_PopFromQueue<unsigned int>(qData);
    ES2Texture::BindTexture(tex->texID, 5, true);
    switch (anisoMode)
    {
    case AM_Normal:
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 2.0f);
        break;
    case AM_High:
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4.0f);
        break;
    }
}

void RQ_Command_rqTextureWrap(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    RQWrapMode wrapX = (RQWrapMode)RQ_PopFromQueue<unsigned int>(qData);
    RQWrapMode wrapY = (RQWrapMode)RQ_PopFromQueue<unsigned int>(qData);
    ES2Texture::BindTexture(tex->texID, 5, true);
    switch (wrapX)
    {
    case WM_Clamp:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        break;
    case WM_Repeat:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        break;
    }
    switch (wrapY)
    {
    case WM_Clamp:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        break;
    case WM_Repeat:
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        break;
    }
}

struct ES2TexFormatInfo
{
    RQTextureFormat sanityCheck;
    bool isCompressed;
    GLenum format;
    GLenum type;
};

ES2TexFormatInfo formatTable[19] = {
    {TF_RGBA_8888, false, GL_RGBA, GL_UNSIGNED_BYTE},
    {TF_RGB_888, false, GL_RGB, GL_UNSIGNED_BYTE},
    {TF_RGB_565, false, GL_RGB, GL_UNSIGNED_SHORT_5_6_5},
    {TF_RGBA_5551, false, GL_RGBA, GL_UNSIGNED_SHORT_5_5_5_1},
    {TF_RGBA_4444, false, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4},
    {TF_L_8, false, GL_LUMINANCE, GL_UNSIGNED_BYTE},
    {TF_LA_88, false, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE},
    {TF_DXT1, true, GL_RGB, 0x83f0},
    {TF_DXT1A, true, GL_RGBA, 0x83f1},
    {TF_DXT3, true, GL_RGBA, 0x83f2},
    {TF_DXT5, true, GL_RGBA, 0x83f3},
    {TF_ATC_NoAlpha, true, GL_RGB, 0x8c92},
    {TF_ATC_InterpAlpha, true, GL_RGBA, 0x87ee},
    {TF_ATC_ExplicitAlpha, true, GL_RGBA, 0x8c93},
    {TF_PVR_2BPP_RGB, true, GL_RGB, 0x8c01},
    {TF_PVR_2BPP_RGBA, true, GL_RGBA, 0x8c03},
    {TF_PVR_4BPP_RGB, true, GL_RGB, 0x8c00},
    {TF_PVR_4BPP_RGBA, true, GL_RGBA, 0x8c02},
    {TF_ETC1, true, GL_RGB, 0x8d64},
};

void RQ_Command_rqTextureMip(char *&qData)
{
    ES2Texture *tex = RQ_PopFromQueue<ES2Texture *>(qData);
    unsigned int level = RQ_PopFromQueue<unsigned int>(qData);
    unsigned int size = RQ_PopFromQueue<unsigned int>(qData);
    unsigned int dataSize = RQ_PopFromQueue<unsigned int>(qData);
    const void *imgData;
    if (dataSize)
        imgData = RQ_GetDataQueue(qData, size);
    else
        imgData = RQ_PopFromQueueAligned<const void *>(qData);
    ES2Texture::BindTexture(tex->texID, 5, true);
    const void *queueData = imgData;
    unsigned int physX = RQMax(tex->GetWidth() >> level, 1u);
    unsigned int physY = RQMax(tex->GetHeight() >> level, 1u);
    ES2TexFormatInfo info = formatTable[tex->GetFormat()];
    if (info.isCompressed)
    {
        if (RQHasCap(RQC_ATC))
        {
            switch (tex->GetFormat())
            {
            case TF_DXT1:
                ATCConvertFromDXT1(physX, physY, (void *)imgData);
                info.type = 0x8c92;
                break;
            case TF_DXT1A:
                imgData = ATCConvertFromDXT1A(physX, physY, (void *)imgData);
                size *= 2;
                info.type = 0x8c93;
                break;
            case TF_DXT3:
                ATCConvertFromDXT3(physX, physY, (void *)imgData);
                info.type = 0x8c93;
                break;
            case TF_DXT5:
                ATCConvertFromDXT5(physX, physY, (void *)imgData);
                info.type = 0x87ee;
                break;
            default:
                break;
            }
        }
        if (!RQHasCap(RQC_DXT) && !RQHasCap(RQC_ATC) && tex->GetFormat() >= TF_DXT1 && tex->GetFormat() <= TF_DXT5)
            wrapped_glCompressedTexImage2D(GL_TEXTURE_2D, level, info.type, physX, physY, size, imgData);
        else
        {
            if (info.type == 0x8c02)
            {
                int newSize = (RQMax((int)physX, 8) * RQMax((int)physY, 8) * 4 + 7) / 8;
                size = newSize;
            }
            glCompressedTexImage2D(GL_TEXTURE_2D, level, info.type, physX, physY, 0, size, imgData);
        }
    }
    else
        glTexImage2D(GL_TEXTURE_2D, level, info.format, physX, physY, 0, info.format, info.type, imgData);
    if (imgData != queueData)
        free((void *)imgData);
}

class ES2RenderTarget : public RQRenderTarget
{
public:
    GLuint colorBuffer;
    GLuint depthBuffer;
    GLuint frameBuffer;
    static GLuint backBuffer;

    ES2RenderTarget(unsigned int width, unsigned int height, RQTargetColorType colorType, RQTargetDepthType depthType)
        : RQRenderTarget(colorType, depthType),
          colorBuffer(0),
          depthBuffer(0),
          frameBuffer(0)
    {
        targetTexture = new ES2Texture(this, width, height);
    }
    ES2RenderTarget(unsigned int width, unsigned int height, RQTargetColorType colorType, ES2RenderTarget *shared)
        : RQRenderTarget(colorType, shared->GetDepthType()),
          colorBuffer(0),
          depthBuffer(0),
          frameBuffer(0)
    {
        sharedDepth = shared;
        targetTexture = new ES2Texture(this, width, height);
    }
    static void ResolveBackBuffer()
    {
        if (backBuffer == (GLuint)-1)
        {
            GLuint currentBuffer;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, (GLint *)&currentBuffer);
            backBuffer = currentBuffer;
        }
    }
};

GLuint ES2RenderTarget::backBuffer = (GLuint)-1;
static float curClearDepth = -1.0f;
static int curClearStencil = -1;
static ES2RenderTarget *currentTarget;

RQRenderTarget *RQRenderTarget::Create(unsigned int width, unsigned int height, RQTargetColorType colorType,
                                       RQTargetDepthType depthType)
{
    ES2RenderTarget *ret = new ES2RenderTarget(width, height, colorType, depthType);
    renderQueue->QueueCommand(rqTargetCreate);
    {
        const ES2RenderTarget *send = ret;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    return ret;
}

RQRenderTarget *RQRenderTarget::Create(unsigned int width, unsigned int height, RQTargetColorType colorType,
                                       RQRenderTarget *sharedDepth)
{
    ES2RenderTarget *ret = new ES2RenderTarget(width, height, colorType, (ES2RenderTarget *)sharedDepth);
    renderQueue->QueueCommand(rqTargetCreate);
    {
        const ES2RenderTarget *send = ret;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
    return ret;
}

void RQRenderTarget::Select(RQRenderTarget *toSelect, bool force)
{
    if (selected != toSelect || force)
    {
        selected = toSelect;
        renderQueue->QueueCommand(rqTargetSelect);
        {
            const ES2RenderTarget *send = (ES2RenderTarget *)toSelect;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
        if (toSelect && toSelect->GetWidth() == toSelect->GetHeight())
        {
            renderQueue->QueueCommand(rqDisableCull);
            {
                const unsigned int send = 1;
                renderQueue->QueueData(&send, sizeof(send));
            }
            renderQueue->ApplyQueued();
        }
        else
        {
            renderQueue->QueueCommand(rqDisableCull);
            {
                const unsigned int send = 0;
                renderQueue->QueueData(&send, sizeof(send));
            }
            renderQueue->ApplyQueued();
        }
    }
}

void RQRenderTarget::Delete(RQRenderTarget *toDelete)
{
    if (selected == toDelete)
    {
        renderQueue->QueueCommand(rqTargetSelect);
        {
            const ES2RenderTarget *send = NULL;
            renderQueue->QueueData(&send, sizeof(send));
        }
        renderQueue->ApplyQueued();
        selected = NULL;
    }
    renderQueue->QueueCommand(rqTargetDelete);
    {
        const ES2RenderTarget *send = (ES2RenderTarget *)toDelete;
        renderQueue->QueueData(&send, sizeof(send));
    }
    renderQueue->ApplyQueued();
}

void RQ_Command_rqTargetCreate(char *&qData)
{
    ES2RenderTarget *target = RQ_PopFromQueue<ES2RenderTarget *>(qData);
    ES2Texture *texture = (ES2Texture *)target->GetTexture();
    const unsigned int width = texture->GetWidth();
    const unsigned int height = texture->GetHeight();
    ES2RenderTarget::ResolveBackBuffer();
    GLuint currentBuffer;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, (GLint *)&currentBuffer);
    if (!target->GetSharedDepth())
    {
        if (target->GetDepthType() != TDT_None)
        {
            glGenRenderbuffers(1, &target->depthBuffer);
            glBindRenderbuffer(GL_RENDERBUFFER, target->depthBuffer);
            switch (target->GetDepthType())
            {
            case TDT_LowAcc:
                glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
                break;
            case TDT_HighAcc:
                if (RQHasCap(RQC_NonLinearZ))
                    glRenderbufferStorage(GL_RENDERBUFFER, 0x8e2c, width, height);
                else if (RQHasCap(RQC_Depth24))
                    glRenderbufferStorage(GL_RENDERBUFFER, 0x81a6, width, height);
                else
                    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
                break;
            default:
                break;
            }
        }
    }
    glGenRenderbuffers(1, &target->colorBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, target->colorBuffer);
    if (target->GetColorType() == TCT_RGB_565 || !RQHasCap(RQC_RenderRGBA8))
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGB565, width, height);
    else
        glRenderbufferStorage(GL_RENDERBUFFER, 0x8058, width, height);
    glGenFramebuffers(1, &target->frameBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, target->frameBuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, target->colorBuffer);
    if (target->GetSharedDepth())
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                                  ((ES2RenderTarget *)target->GetSharedDepth())->depthBuffer);
    else if (target->GetDepthType() != TDT_None)
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, target->depthBuffer);
    glGenTextures(1, &texture->texID);
    ES2Texture::BindTexture(texture->texID, 5, true);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (target->GetColorType() == TCT_RGB_565)
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    else
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture->texID, 0);
    GLenum result = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, currentBuffer);
}

void RQ_Command_rqTargetSelect(char *&qData)
{
    ES2RenderTarget *target = RQ_PopFromQueue<ES2RenderTarget *>(qData);
    currentTarget = target;
    if (!target)
    {
        ES2RenderTarget::ResolveBackBuffer();
        glBindFramebuffer(GL_FRAMEBUFFER, ES2RenderTarget::backBuffer);
        glViewport(0, 0, OS_ScreenGetWidth(), OS_ScreenGetHeight());
    }
    else
    {
        glBindFramebuffer(GL_FRAMEBUFFER, target->frameBuffer);
        glViewport(0, 0, target->GetWidth(), target->GetHeight());
    }
}

void RQ_Command_rqTargetDelete(char *&qData)
{
    ES2RenderTarget *target = RQ_PopFromQueue<ES2RenderTarget *>(qData);
    if (target->GetTexture())
        delete target->GetTexture();
    glDeleteFramebuffers(1, &target->frameBuffer);
    glDeleteRenderbuffers(1, &target->colorBuffer);
    glDeleteRenderbuffers(1, &target->depthBuffer);
    delete target;
}

void RQ_Command_rqTargetViewport(char *&qData)
{
    int x = RQ_PopFromQueue<int>(qData);
    int y = RQ_PopFromQueue<int>(qData);
    unsigned int width = RQ_PopFromQueue<unsigned int>(qData);
    unsigned int height = RQ_PopFromQueue<unsigned int>(qData);
    glViewport(x, y, width, height);
}

void RQ_Command_rqTargetScissor(char *&qData)
{
    int x = RQ_PopFromQueue<int>(qData);
    int y = RQ_PopFromQueue<int>(qData);
    unsigned int width = RQ_PopFromQueue<unsigned int>(qData);
    unsigned int height = RQ_PopFromQueue<unsigned int>(qData);
    if (x + y + width + height == 0)
    {
        glDisable(GL_SCISSOR_TEST);
        return;
    }
    int targetHeight;
    if (currentTarget)
        targetHeight = currentTarget->GetHeight();
    else
        targetHeight = OS_ScreenGetHeight();
    glScissor(x, targetHeight - (y + height), width, height);
    glEnable(GL_SCISSOR_TEST);
}

static RQVector curClearColor(-1.0f, -1.0f, -1.0f, -1.0f);

void RQ_Command_rqTargetClear(char *&qData)
{
    unsigned int flags = RQ_PopFromQueue<unsigned int>(qData);
    const RQVector *clearColor = RQ_GetFromQueue<RQVector>(qData);
    float clearDepth = RQ_PopFromQueue<float>(qData);
    int stencil = RQ_PopFromQueue<int>(qData);
    if (*clearColor != curClearColor)
    {
        curClearColor = *clearColor;
        glClearColor(clearColor->x, clearColor->y, clearColor->z, clearColor->w);
    }
    if (clearDepth != curClearDepth)
    {
        curClearDepth = clearDepth;
        glClearDepthf(clearDepth);
    }
    if (stencil != curClearStencil)
    {
        curClearStencil = stencil;
        glClearStencil(stencil);
    }
    unsigned int glFlags = 0;
    glFlags |= (flags & 1) ? GL_COLOR_BUFFER_BIT : 0;
    glFlags |= (flags & 2) ? GL_DEPTH_BUFFER_BIT : 0;
    glFlags |= (flags & 4) ? GL_STENCIL_BUFFER_BIT : 0;
    glClear(glFlags);
}
