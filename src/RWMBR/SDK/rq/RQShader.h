// Partial: declarations are added as decompiled units need them.
#pragma once

enum RQShaderVectorConstantID
{
    SCV_AmbientLightColor,
    SCV_DirLightDiffuseColor,
    SCV_DirLightDirection,
    SCV_DirBackLightDirection,
    SCV_DirLight2DiffuseColor,
    SCV_DirLight2Direction,
    SCV_DirLight3DiffuseColor,
    SCV_DirLight3Direction,
    SCV_MaterialEmissive,
    SCV_MaterialAmbient,
    SCV_MaterialDiffuse,
    SCV_EnvMapCoefficient,
    SCV_CameraPosition,
    SCV_FogDistances,
    SCV_FogColor,
    SCV_ContrastMult,
    SCV_ContrastAdd,
    SCV_DetailTilingFactor,
    SCV_AlphaModulate,
    SCV_ColorInterp,
    SCV_RedGrade,
    SCV_GreenGrade,
    SCV_BlueGrade,
    SCV_WaterSpecs,
    SCV_MAX,
};

enum RQShaderMatrixConstantID
{
    SCM_ProjectionMatrix,
    SCM_ViewMatrix,
    SCM_ObjectMatrix,
    SCM_NormalMatrix,
    SCM_MAX,
};

class RQShader
{
protected:
    RQShader();
public:
    virtual ~RQShader();
    virtual void SetVectorConstant(RQShaderVectorConstantID, const float *, int) = 0;
    virtual void SetMatrixConstant(RQShaderMatrixConstantID, const float *) = 0;
    virtual void SetBonesConstant(int, const float *) = 0;
    virtual void SetColorAttribute(const float *) = 0;
    virtual void Select() = 0;
    static bool BuildSource(unsigned int flags, const char **pixelSource, const char **vertexSource);
};
