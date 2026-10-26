// Work in progress: a partial draft. Not drafted yet: OrBlockToPixels and AssignBlockToPixels (templates, u16 and
// u32), dxtSwizzler_DecodeDXTColorBlock (u16), dxtSwizzler_DecodeDXTColorBlock8888, and
// dxtSwizzler_CreateUncompressedTexture16 (1216 bytes) and 32 (1900 bytes), which decode DXT blocks into 16- or
// 32-bit pixels through those helpers. The DXT-to-ATC index table (lut) has to come out in .rodata.cst16 8-aligned:
// ld merges it with RQES2ATCConversion.cpp's (see that wip unit's first comment); an 8-aligned constant-pool entry
// suggests the original's lut became a <4 x i32> vector constant. Unconfirmed.
#include <stdlib.h>
#include <string.h>

#include "DXTTextureSwizzler.h"
#include "../../rq/RenderQueue.h"
#include "../../rq/RQTexture.h"

typedef unsigned char u1;
typedef unsigned short u2;
typedef unsigned int u4;

// OpenGL ES's (GLES2/gl2.h, gl2ext.h)
#define GL_RGB 0x1907
#define GL_RGBA 0x1908
#define GL_UNSIGNED_SHORT_5_6_5 0x8363
#define GL_ATC_RGB_AMD 0x8C92
#define GL_ATC_RGBA_EXPLICIT_ALPHA_AMD 0x8C93
#define GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD 0x87EE

extern "C" void glCompressedTexImage2D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height,
                                       GLint border, GLsizei imageSize, const void *data);
extern "C" void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height,
                             GLint border, GLenum format, GLenum type, const void *pixels);

struct alphablock
{
    u1 alpha0;
    u1 alpha1;
    u1 a[6];
};

struct DXT3alphablock
{
    u1 b_a;
    u1 d_c;
    u1 f_e;
    u1 h_g;
    u1 j_i;
    u1 l_k;
    u1 n_m;
    u1 p_o;
};

struct colorblock
{
    u2 color0;
    u2 color1;
    u1 d_c_b_a;
    u1 h_g_f_e;
    u1 l_k_j_i;
    u1 p_o_n_m;
};

struct DXT3block
{
    DXT3alphablock alpha;
    colorblock color;
};

struct DXT5block
{
    alphablock alpha;
    colorblock color;
};

struct pvrblock
{
    u1 d_c_b_a;
    u1 h_g_f_e;
    u1 l_k_j_i;
    u1 p_o_n_m;
    u2 color0;
    u2 color1;
};

extern "C" SwizzledTextureFormat NativeFormat;
SwizzledTextureFormat NativeFormat = STF_UNKNOWN;

template <typename ValueIn>
inline ValueIn Max(ValueIn x, ValueIn y)
{
    return x < y ? y : x;
}

inline void dxtSwizzler_GetNativeFormat()
{
    if (RQHasCap(RQC_DXT))
    {
        NativeFormat = STF_DXT;
    }
    else if (RQHasCap(RQC_ATC))
    {
        NativeFormat = STF_ATC;
    }
    else
    {
        NativeFormat = STF_UNC;
    }
}

// not drafted yet
u1 *dxtSwizzler_CreateUncompressedTexture16(GLenum format, unsigned int width, unsigned int height, const void *data,
                                            GLenum &newFormat);
u1 *dxtSwizzler_CreateUncompressedTexture32(GLenum format, unsigned int width, unsigned int height, const void *data,
                                            GLenum &newFormat);

// DXT's 2-bit colour indices to ATC's (DXT orders the colours 0, 1, 2/3 and 1/3; ATC 0, 1/3, 2/3, 1)
inline u4 dxtSwizzler_DXTbitstoATCbits(u4 bits)
{
    const u4 lut[4] = {0, 3, 1, 2};

    u4 a = lut[bits & 3];
    u4 b = lut[(bits >> 2) & 3];
    u4 c = lut[(bits >> 4) & 3];
    u4 d = lut[(bits >> 6) & 3];

    return a | (b << 2) | (c << 4) | (d << 6);
}

inline void dxtSwizzler_DXTCtoATCC(colorblock *block)
{
    // ATC's first colour is 555
    u4 color0b = block->color0 & 0x1f;
    block->color0 = ((block->color0 >> 1) & 0x7fe0) | color0b;

    block->d_c_b_a = dxtSwizzler_DXTbitstoATCbits(block->d_c_b_a);
    block->h_g_f_e = dxtSwizzler_DXTbitstoATCbits(block->h_g_f_e);
    block->l_k_j_i = dxtSwizzler_DXTbitstoATCbits(block->l_k_j_i);
    block->p_o_n_m = dxtSwizzler_DXTbitstoATCbits(block->p_o_n_m);
}

void dxtSwizzler_InlineSwizzleATC(GLenum format, GLuint width, GLuint height, const GLvoid *data, GLenum &newFormat)
{
    switch (format)
    {
    case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
    {
        newFormat = GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD;

        int s = Max<unsigned int>(width / 4, 1) * Max<unsigned int>(height / 4, 1);
        DXT5block *blocks = (DXT5block *)data;
        for (int i = 0; i < s; i++)
        {
            dxtSwizzler_DXTCtoATCC(&blocks[i].color);
        }
    }
    break;

    case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
    {
        newFormat = GL_ATC_RGBA_EXPLICIT_ALPHA_AMD;

        int s = Max<unsigned int>(width / 4, 1) * Max<unsigned int>(height / 4, 1);
        DXT3block *blocks = (DXT3block *)data;
        for (int i = 0; i < s; i++)
        {
            dxtSwizzler_DXTCtoATCC(&blocks[i].color);
        }
    }
    break;

    case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
    {
        newFormat = GL_ATC_RGB_AMD;

        int s = Max<unsigned int>(width / 4, 1) * Max<unsigned int>(height / 4, 1);
        colorblock *blocks = (colorblock *)data;
        for (int i = 0; i < s; i++)
        {
            dxtSwizzler_DXTCtoATCC(&blocks[i]);
        }
    }
    break;
    }
}

inline u4 dxtSwizzler_DXTbitstoPVRbits(u4 bits)
{
    const u4 lut[4] = {0, 3, 1, 2};

    u4 a = lut[bits & 3];
    u4 b = lut[(bits >> 2) & 3];
    u4 c = lut[(bits >> 4) & 3];
    u4 d = lut[(bits >> 6) & 3];

    return a | (b << 2) | (c << 4) | (d << 6);
}

inline void dxtSwizzler_DXTCtoPVRC(colorblock *block, pvrblock *destBlock)
{
    u2 newColor0, newColor1;

    newColor0 = ((block->color0 >> 1) & 0x7fe0) | (block->color0 & 0x1f);
    newColor1 = ((block->color1 >> 1) & 0x7fe0) | (block->color1 & 0x1e);

    destBlock->color0 = newColor0 | 0x8000;
    destBlock->color1 = newColor1 | 0x8000;

    destBlock->d_c_b_a = dxtSwizzler_DXTbitstoPVRbits(block->d_c_b_a);
    destBlock->h_g_f_e = dxtSwizzler_DXTbitstoPVRbits(block->h_g_f_e);
    destBlock->l_k_j_i = dxtSwizzler_DXTbitstoPVRbits(block->l_k_j_i);
    destBlock->p_o_n_m = dxtSwizzler_DXTbitstoPVRbits(block->p_o_n_m);
}

void dxtSwizzler_SwizzlePVR(GLuint width, GLuint height, const GLvoid *data)
{
    const int blockWidth = Max<unsigned int>(width / 4, 1);
    const int blockHeight = Max<unsigned int>(height / 4, 1);
    int s = blockWidth * blockHeight;

    colorblock *scratch = (colorblock *)malloc(s * sizeof(colorblock));
    memcpy(scratch, data, s * sizeof(colorblock));

    colorblock *blocks = scratch;
    pvrblock *dest = (pvrblock *)data;

    for (int i = 0; i < s; i++)
    {
        const int blockX = i % blockWidth;
        const int blockY = i / blockWidth;

        int mortonCoord =
            ((blockY & 0x001) << 0) | ((blockY & 0x002) << 1) | ((blockY & 0x004) << 2) | ((blockY & 0x008) << 3) |
            ((blockY & 0x010) << 4) | ((blockY & 0x020) << 5) | ((blockY & 0x040) << 6) | ((blockY & 0x080) << 7) |
            ((blockY & 0x100) << 8) | ((blockY & 0x200) << 9) | ((blockY & 0x400) << 10) | ((blockY & 0x800) << 11) |
            ((blockX & 0x001) << 1) | ((blockX & 0x002) << 2) | ((blockX & 0x004) << 3) | ((blockX & 0x008) << 4) |
            ((blockX & 0x010) << 5) | ((blockX & 0x020) << 6) | ((blockX & 0x040) << 7) | ((blockX & 0x080) << 8) |
            ((blockX & 0x100) << 9) | ((blockX & 0x200) << 10) | ((blockX & 0x400) << 11) | ((blockX & 0x800) << 12);

        dxtSwizzler_DXTCtoPVRC(&blocks[i], &dest[mortonCoord]);
    }

    free(scratch);
}

void wrapped_glCompressedTexImage2D(RQTexture *&target, GLint level, GLenum internalformat, GLsizei width,
                                    GLsizei height, GLsizei imageSize, const void *data, bool hasMips)
{
    if (NativeFormat == STF_UNKNOWN)
    {
        dxtSwizzler_GetNativeFormat();
    }

    if (target == NULL)
    {
        RQTextureFormat format;

        switch (NativeFormat)
        {
        case STF_DXT:
            switch (internalformat)
            {
            case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
                format = TF_DXT1;
                break;
            case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
                format = TF_DXT1A;
                break;
            case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
                format = TF_DXT3;
                break;
            case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
                format = TF_DXT5;
                break;
            default:
                format = TF_RGB_565;
                break;
            }
            break;

        case STF_ATC:
            switch (internalformat)
            {
            case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
            case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
                format = TF_ATC_NoAlpha;
                break;
            case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
                format = TF_ATC_ExplicitAlpha;
                break;
            case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
                format = TF_ATC_InterpAlpha;
                break;
            default:
                format = TF_RGB_565;
                break;
            }
            break;

        case STF_PVR:
            if (internalformat == GL_COMPRESSED_RGB_S3TC_DXT1_EXT && width == height)
            {
                format = TF_PVR_4BPP_RGB;
                break;
            }
            // fall through: PVR only takes square DXT1, the rest is decompressed

        case STF_UNC:
            if (internalformat == GL_COMPRESSED_RGBA_S3TC_DXT3_EXT ||
                internalformat == GL_COMPRESSED_RGBA_S3TC_DXT5_EXT)
            {
                format = TF_RGBA_4444;
            }
            else
            {
                format = TF_RGB_565;
            }
            break;

        default:
            format = TF_RGB_565;
            break;
        }

        target = RQTexture::Create(format, width, height, hasMips);
        target->SetWrap(WM_Repeat, WM_Repeat);
    }

    switch (NativeFormat)
    {
    case STF_DXT:
        target->UploadMip(level, data);
        break;

    case STF_ATC:
    {
        GLenum newFormat;

        dxtSwizzler_InlineSwizzleATC(internalformat, width, height, data, newFormat);
        target->UploadMip(level, data);
    }
    break;

    case STF_PVR:
        if (internalformat == GL_COMPRESSED_RGB_S3TC_DXT1_EXT && width == height)
        {
            dxtSwizzler_SwizzlePVR(width, height, data);
            target->UploadMip(level, data);
            break;
        }
        // fall through

    case STF_UNC:
    {
        GLenum newFormat;
        u1 *newData = dxtSwizzler_CreateUncompressedTexture16(internalformat, width, height, data, newFormat);

        if (newData)
        {
            target->UploadMip(level, newData);
            free(newData);
        }
        else
        {
            target->UploadMip(level, data);
        }
    }
    break;

    default:
        break;
    }
}

void wrapped_glCompressedTexImage2D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height,
                                    GLsizei imageSize, const void *data)
{
    if (NativeFormat == STF_UNKNOWN)
    {
        dxtSwizzler_GetNativeFormat();
    }

    switch (NativeFormat)
    {
    case STF_DXT:
        glCompressedTexImage2D(target, level, internalformat, width, height, 0, imageSize, data);
        break;

    case STF_ATC:
    {
        GLenum newFormat;

        dxtSwizzler_InlineSwizzleATC(internalformat, width, height, data, newFormat);
        glCompressedTexImage2D(target, level, newFormat, width, height, 0, imageSize, data);
    }
    break;

    case STF_PVR:
    case STF_UNC:
    {
        GLenum newFormat;
        u1 *newData = dxtSwizzler_CreateUncompressedTexture16(internalformat, width, height, data, newFormat);

        if (newData)
        {
            if (newFormat == GL_UNSIGNED_SHORT_5_6_5)
            {
                glTexImage2D(target, level, GL_RGB, width, height, 0, GL_RGB, newFormat, newData);
            }
            else
            {
                glTexImage2D(target, level, GL_RGBA, width, height, 0, GL_RGBA, newFormat, newData);
            }

            free(newData);
        }
        else
        {
            glCompressedTexImage2D(target, level, internalformat, width, height, 0, imageSize, data);
        }
    }
    break;

    default:
        break;
    }
}

void *ConvertDXTToRaw8888(const void *data, RQTextureFormat format, unsigned int w, unsigned int h)
{
    GLenum internalformat;

    switch (format)
    {
    case TF_DXT1:
        internalformat = GL_COMPRESSED_RGB_S3TC_DXT1_EXT;
        break;
    case TF_DXT1A:
        internalformat = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
        break;
    case TF_DXT3:
        internalformat = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
        break;
    default:
        internalformat = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
        break;
    }

    GLenum newFormat;
    return dxtSwizzler_CreateUncompressedTexture32(internalformat, w, h, data, newFormat);
}

void *ConvertDXTToRaw16(const void *data, RQTextureFormat format, unsigned int w, unsigned int h)
{
    GLenum internalformat;

    switch (format)
    {
    case TF_DXT1:
        internalformat = GL_COMPRESSED_RGB_S3TC_DXT1_EXT;
        break;
    case TF_DXT1A:
        internalformat = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
        break;
    case TF_DXT3:
        internalformat = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
        break;
    case TF_DXT5:
        internalformat = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
        break;
    default:
        internalformat = 0;
        break;
    }

    GLenum newFormat;
    return dxtSwizzler_CreateUncompressedTexture16(internalformat, w, h, data, newFormat);
}
