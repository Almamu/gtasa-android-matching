// Partial: declarations are added as decompiled units need them.
#pragma once

enum RQVertexAttributeType
{
    VAT_Position,
    VAT_TexCoord,
    VAT_Normal,
    VAT_Color,
    VAT_BoneWeight,
    VAT_BoneIndices,
    VAT_Color2,
    VAT_MAX,
};

enum RQVertexAttributeFormat
{
    VAF_Float,
    VAF_Byte,
    VAF_UByte,
    VAF_Short,
    VAF_UShort,
    VAF_CMP,
};
