// RQES2Texture.cpp: a partial draft. Of the 26 functions drafted, 25 match (the resource pool, es2TexPool and its
// static initializer, ES2InitTextures, RQ_Command_rqCleanup, GetES2TargetFormat, every ES2Texture method (the
// original's COMDAT copies), RQTexture::Create and Delete, the texture commands and both RQRenderTarget::Create).
// Left:
// - RQ_Command_rqTextureMip: 476 bytes against 480. The original keeps the final `useData != imgData` test (and
//   free) on the uncompressed path too (`mov r4, r8; cmp r8, r4`, tail-duplicated); ours threads that path straight
//   to the return. Register allocation differs from the start because of it.
// - Not drafted yet: RQRenderTarget::Select and Delete and the target commands (rqTargetCreate, rqTargetSelect,
//   rqTargetDelete, rqTargetViewport, rqTargetScissor, rqTargetClear), from 0xc38 in the piece. currentTarget,
//   curClearColor/Depth/Stencil and ES2RenderTarget::backBuffer are theirs.
// The data (formatTable, curActiveTexture 0xff, boundTextures all -1, backBuffer -1, curClearDepth -1.0f,
// curClearStencil -1, and es2TexPool, activeTextures, currentTarget, curClearColor in .bss) is written out but not
// checked against the piece yet.
#include <stdlib.h>
#include "RQES2.h"
#include "../RQTexture.h"
#include "../RQRenderTarget.h"
#include "../RQVector.h"
#include "../../../../OSWrapper/OS_BASE/LIB/LIBArray.h"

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
    ES2ResourceContainer(unsigned int maxSize)
        : maxUnusedSize(maxSize),
          curSize(0)
    {
    }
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
    {
        const void *queueData = RQ_PopFromQueueAligned<const void *>(qData);
        imgData = queueData;
    }
    ES2Texture::BindTexture(tex->texID, 5, true);
    unsigned int physX = RQMax(tex->GetWidth() >> level, 1u);
    unsigned int physY = RQMax(tex->GetHeight() >> level, 1u);
    ES2TexFormatInfo info = formatTable[tex->GetFormat()];
    void *useData = (void *)imgData;
    if (!info.isCompressed)
        glTexImage2D(GL_TEXTURE_2D, level, info.format, physX, physY, 0, info.format, info.type, useData);
    else
    {
        if (RQHasCap(RQC_ATC))
        {
            switch (tex->GetFormat())
            {
            case TF_DXT1:
                ATCConvertFromDXT1(physX, physY, useData);
                info.type = 0x8c92;
                break;
            case TF_DXT1A:
                useData = ATCConvertFromDXT1A(physX, physY, useData);
                size *= 2;
                info.type = 0x8c93;
                break;
            case TF_DXT3:
                ATCConvertFromDXT3(physX, physY, useData);
                info.type = 0x8c93;
                break;
            case TF_DXT5:
                ATCConvertFromDXT5(physX, physY, useData);
                info.type = 0x87ee;
                break;
            default:
                break;
            }
        }
        if (!RQHasCap(RQC_DXT) && !RQHasCap(RQC_ATC) && tex->GetFormat() >= TF_DXT1 && tex->GetFormat() <= TF_DXT5)
            wrapped_glCompressedTexImage2D(GL_TEXTURE_2D, level, info.type, physX, physY, size, useData);
        else
        {
            if (info.type == 0x8c02)
            {
                int newSize = (RQMax((int)physX, 8) * RQMax((int)physY, 8) * 4 + 7) / 8;
                size = newSize;
            }
            glCompressedTexImage2D(GL_TEXTURE_2D, level, info.type, physX, physY, 0, size, useData);
        }
    }
    if (useData != imgData)
        free(useData);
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
};

GLuint ES2RenderTarget::backBuffer = (GLuint)-1;
static float curClearDepth = -1.0f;
static int curClearStencil = -1;
static ES2RenderTarget *currentTarget;
static RQVector curClearColor(-1.0f, -1.0f, -1.0f, -1.0f);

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
