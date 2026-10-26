// All four functions match (tools/funcdiff.py), but the unit doesn't link identical: the original's lut (below)
// went into .rodata.cst16 8-aligned, so ld merged it with DXTTextureSwizzler.cpp's identical 8-aligned table (this
// unit's piece has no .rodata). Ours is 4-aligned, so ld keeps a second copy and .rodata grows by 16 bytes.
// `__attribute__((aligned(8)))` on lut gives the alignment, but then clang names the table
// (_ZZL28dxtSwizzler_DXTbitstoATCbitsjE3lut) and the extra local symbol changes .symtab. Unconfirmed where the 8
// comes from (ARM's CodeGenPrepare raises the alignment of a memcpy's global source to 8, so perhaps a memcpy of
// the table survived until then in the original). The DWARF rules out a differently typed table: lut is a u32[4]
// local (line 74, its location a register holding its address), not a static or a 64-bit array.
#include <stdlib.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

struct alphablock
{
    u8 alpha0;
    u8 alpha1;
    u8 a[6];
};

struct DXT3alphablock
{
    union
    {
        struct
        {
            u8 b_a;
            u8 d_c;
            u8 f_e;
            u8 h_g;
            u8 j_i;
            u8 l_k;
            u8 n_m;
            u8 p_o;
        };
        u8 b[8];
    };
};

struct colorblock
{
    union
    {
        struct
        {
            u16 color0;
            u16 color1;
            u8 d_c_b_a;
            u8 h_g_f_e;
            u8 l_k_j_i;
            u8 p_o_n_m;
        };
        u8 b[8];
    };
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

// The DWARF places Max and the two dxtSwizzler helpers in driver/mbr/DXTTextureSwizzler.cpp (the unit shares them
// with it somehow; unconfirmed how). They're written here, the helpers static: as plain inline functions clang
// doesn't inline them.
template <typename ValueIn>
inline ValueIn Max(ValueIn x, ValueIn y)
{
    return x < y ? y : x;
}

// DXT's 2-bit colour indices to ATC's (DXT orders the colours 0, 1, 2/3 and 1/3; ATC 0, 1/3, 2/3, 1)
static u32 dxtSwizzler_DXTbitstoATCbits(u32 bits)
{
    const u32 lut[4] = {0, 3, 1, 2};

    u32 a = lut[bits & 3];
    u32 b = lut[(bits >> 2) & 3];
    u32 c = lut[(bits >> 4) & 3];
    u32 d = lut[(bits >> 6) & 3];

    return a | (b << 2) | (c << 4) | (d << 6);
}

static void dxtSwizzler_DXTCtoATCC(colorblock *block)
{
    // ATC's first colour is 555
    u32 color0b = block->color0 & 0x1f;
    u32 color0g = (block->color0 >> 6) & 0x1f;
    u32 color0r = (block->color0 >> 11) & 0x1f;
    block->color0 = (((color0r << 5) | color0g) << 5) | color0b;

    block->d_c_b_a = dxtSwizzler_DXTbitstoATCbits(block->d_c_b_a);
    block->h_g_f_e = dxtSwizzler_DXTbitstoATCbits(block->h_g_f_e);
    block->l_k_j_i = dxtSwizzler_DXTbitstoATCbits(block->l_k_j_i);
    block->p_o_n_m = dxtSwizzler_DXTbitstoATCbits(block->p_o_n_m);
}

void ATCConvertFromDXT1(int width, int height, void *imgData)
{
    int s = Max<unsigned int>(width / 4, 1) * Max<unsigned int>(height / 4, 1);
    colorblock *blocks = (colorblock *)imgData;

    for (int i = 0; i < s; i++)
        dxtSwizzler_DXTCtoATCC(&blocks[i]);
}

void *ATCConvertFromDXT1A(int width, int height, void *imgData)
{
    int s = Max<unsigned int>(width / 4, 1) * Max<unsigned int>(height / 4, 1);
    DXT3block *destData = (DXT3block *)malloc(s * sizeof(DXT3block));
    colorblock *srcData = (colorblock *)imgData;

    for (int i = 0; i < s; i++)
    {
        destData[i].color = srcData[i];

        if (destData[i].color.color0 > destData[i].color.color1)
        {
            destData[i].alpha.b_a = 0xff;
            destData[i].alpha.d_c = 0xff;
            destData[i].alpha.f_e = 0xff;
            destData[i].alpha.h_g = 0xff;
            destData[i].alpha.j_i = 0xff;
            destData[i].alpha.l_k = 0xff;
            destData[i].alpha.n_m = 0xff;
            destData[i].alpha.p_o = 0xff;
        }
        else
        {
            // index 3 is transparent in DXT1's 3-colour blocks
            destData[i].alpha.b_a = ((srcData[i].d_c_b_a & 0x03) != 0x03 ? 0x0f : 0x00) |
                                    ((srcData[i].d_c_b_a & 0x0c) != 0x0c ? 0xf0 : 0x00);
            destData[i].alpha.d_c = ((srcData[i].d_c_b_a & 0x30) != 0x30 ? 0x0f : 0x00) |
                                    ((srcData[i].d_c_b_a & 0xc0) != 0xc0 ? 0xf0 : 0x00);
            destData[i].alpha.f_e = ((srcData[i].h_g_f_e & 0x03) != 0x03 ? 0x0f : 0x00) |
                                    ((srcData[i].h_g_f_e & 0x0c) != 0x0c ? 0xf0 : 0x00);
            destData[i].alpha.h_g = ((srcData[i].h_g_f_e & 0x30) != 0x30 ? 0x0f : 0x00) |
                                    ((srcData[i].h_g_f_e & 0xc0) != 0xc0 ? 0xf0 : 0x00);
            destData[i].alpha.j_i = ((srcData[i].l_k_j_i & 0x03) != 0x03 ? 0x0f : 0x00) |
                                    ((srcData[i].l_k_j_i & 0x0c) != 0x0c ? 0xf0 : 0x00);
            destData[i].alpha.l_k = ((srcData[i].l_k_j_i & 0x30) != 0x30 ? 0x0f : 0x00) |
                                    ((srcData[i].l_k_j_i & 0xc0) != 0xc0 ? 0xf0 : 0x00);
            destData[i].alpha.n_m = ((srcData[i].p_o_n_m & 0x03) != 0x03 ? 0x0f : 0x00) |
                                    ((srcData[i].p_o_n_m & 0x0c) != 0x0c ? 0xf0 : 0x00);
            destData[i].alpha.p_o = ((srcData[i].p_o_n_m & 0x30) != 0x30 ? 0x0f : 0x00) |
                                    ((srcData[i].p_o_n_m & 0xc0) != 0xc0 ? 0xf0 : 0x00);
        }

        dxtSwizzler_DXTCtoATCC(&destData[i].color);
    }

    return destData;
}

void ATCConvertFromDXT3(int width, int height, void *imgData)
{
    int s = Max<unsigned int>(width / 4, 1) * Max<unsigned int>(height / 4, 1);
    DXT3block *blocks = (DXT3block *)imgData;

    for (int i = 0; i < s; i++)
        dxtSwizzler_DXTCtoATCC(&blocks[i].color);
}

void ATCConvertFromDXT5(int width, int height, void *imgData)
{
    int s = Max<unsigned int>(width / 4, 1) * Max<unsigned int>(height / 4, 1);
    DXT5block *blocks = (DXT5block *)imgData;

    for (int i = 0; i < s; i++)
        dxtSwizzler_DXTCtoATCC(&blocks[i].color);
}
