#include <stdlib.h>
#include <string.h>
#include "stubbedgl.h"
#include "emuinternal.h"
#include "emulight.h"
#include "emushader.h"
#include "../rq/RQMatrix.h"
#include "../rq/RQShader.h"
#include "../rq/RQVector.h"
#include "../rq/RenderQueue.h"
#include "../src/plcore/bacolor.h"

#define GL_AMBIENT 0x1200
#define GL_DIFFUSE 0x1201
#define GL_EMISSION 0x1600

// defined elsewhere; which headers declared these isn't in the DWARF
unsigned int HashString(const char *name);  // texdb/batexdb.cpp
RQShader *RQCreateShader(const char *pSource, const char *vSource, unsigned int flags);  // es2/RQES2Shader.cpp
void RQDeleteShader(RQShader *toDelete);  // es2/RQES2Shader.cpp
void InitShaderCache();  // ImplShaderCache.cpp
void RegisterShader(unsigned int flags);  // ImplShaderCache.cpp
bool rwIsDepthWriteOn();  // driver/mbr/barstate.cpp
int GetMobileEffectSetting();  // the game
float GetAlphaModulate();  // EmuLighting.cpp
EmuLight *GetLightByType(EmuLightType type, unsigned int index);  // EmuLighting.cpp
void SetLightToTypeIndex(EmuLight *light, unsigned int toTypeIndex);  // EmuLighting.cpp
RQVector &GetMaterialParameter(GLenum value);  // EmuLighting.cpp
bool GetMaterialDirty();  // EmuLighting.cpp
void SetMaterialDirty(bool withValue);  // EmuLighting.cpp
const RQVector &GetAmbientLightColor();  // EmuLighting.cpp
bool &GetAmbientLightDirty();  // EmuLighting.cpp
RQVector &GetGlobalColor();  // EmuImmRendering.cpp
bool &GetGlobalColorDirty();  // EmuImmRendering.cpp
void emu_glEndInternal();  // EmuImmRendering.cpp
GLfloat emu_GetEnvMapCoefficient();  // ImplEnvMap.cpp
GLfloat *emu_GetCameraPosition();  // ImplEnvMap.cpp
GLboolean emu_CameraPositionIsDirty();  // ImplEnvMap.cpp
void emu_CameraPositionSetDirty(GLboolean dirty);  // ImplEnvMap.cpp
GLfloat *emu_DistanceFogGetColor();  // ImplEnvMap.cpp
GLfloat *emu_DistanceFogGetParameters();  // ImplEnvMap.cpp
GLboolean emu_DistanceFogIsDirty();  // ImplEnvMap.cpp
void emu_DistanceFogSetDirty(GLboolean dirty);  // ImplEnvMap.cpp
bool emu_InternalSkinMatricesDirty();  // ImplSkinning.cpp
GLfloat *emu_InternalSkinGetMatrices();  // ImplSkinning.cpp
GLint emu_InternalSkinGetVectorCount();  // ImplSkinning.cpp
extern float detailTilingFactor;  // EmuTextureUsage.cpp
extern float colorInterp;  // EmuCustomShader.cpp
extern RQVector waterVars;  // the game
extern RwRGBAReal DirectionalLightColourFromDay;  // Code/RwStuff/lights.cpp

EmuShader *EmuShader::ShaderCloset[256];
RQShader *EmuShader::curSelectedShader;

EmuShader *curAssignedShader;

bool ShaderClosetInitialized;

void InitializeShaderCloset()
{
    for (int i = 0; i < 256; i++)
        EmuShader::ShaderCloset[i] = NULL;
    curAssignedShader = NULL;
    ShaderClosetInitialized = true;
    InitShaderCache();
}

void EmuShader::AssignShader(bool hasNormals)
{
    if (curCustomShader)
    {
        if (RQHasCap(RQC_AlphaTest))
        {
            EMU_QUEUE2(rqSetAlphaTest, unsigned int, 0, float, 0.0f)
        }
        return;
    }

    if (!ShaderClosetInitialized)
        InitializeShaderCloset();

    if ((curEmulatorStateFlags & 0x10000000) || !hasNormals)
        ReevaluateLightingFlags(hasNormals);

    unsigned int origRenderFlags = curShaderStateFlags;
    EvaluateRenderFlags();
    unsigned int newRenderFlags = curShaderStateFlags;
    curShaderStateFlags = origRenderFlags;

    if (RQHasCap(RQC_AlphaTest))
    {
        if (newRenderFlags & 1)
        {
            newRenderFlags &= ~1;
            float val = (newRenderFlags & 4) ? GetAlphaModulate() : 1.0f;
            if (newRenderFlags & 0x800)
                val *= 0.8f;
            else if (newRenderFlags & 0x200)
                val *= 0.5f;
            else
                val *= 0.2f;
            EMU_QUEUE2(rqSetAlphaTest, unsigned int, 4, float, val)
        }
        else
        {
            EMU_QUEUE2(rqSetAlphaTest, unsigned int, 0, float, 0.0f)
        }
    }

    if (curAssignedShader && curAssignedShader->programFlags == newRenderFlags)
    {
        curAssignedShader->Select(false);
        return;
    }

    unsigned int bucket = newRenderFlags & 0xff;
    EmuShader *shader = ShaderCloset[bucket];
    while (shader)
    {
        if (shader->programFlags == newRenderFlags)
        {
            shader->Select(true);
            curAssignedShader = shader;
            return;
        }
        shader = shader->nextShader;
    }

    shader = new EmuShader(newRenderFlags);
    curAssignedShader = shader;
    shader->nextShader = ShaderCloset[bucket];
    ShaderCloset[bucket] = shader;
    shader->Select(true);
}

void EmuShader::RecompileShaders()
{
    for (int i = 0; i < 256; i++)
    {
        for (EmuShader *shader = ShaderCloset[i]; shader; shader = shader->nextShader)
            shader->Recompile();
    }
}

void EmuShader::EvaluateRenderFlags()
{
    if ((curShaderStateFlags & 0x201) == 0x200)
        curShaderStateFlags &= ~0x200;

    if (!rwIsDepthWriteOn() || (emu_IsAltRenderTarget() && !emu_IsAltDrawing()))
    {
        if ((curShaderStateFlags & 0x201) == 1)
            curShaderStateFlags &= ~1;
    }

    if ((curShaderStateFlags & 0x3000) == 0x1000)
        curShaderStateFlags &= ~0x1000;

    if (!(curShaderStateFlags & 0x20))
        curShaderStateFlags &= ~0x30800;
    if (curShaderStateFlags & 0x1000040)
        curShaderStateFlags &= ~0x10000;

    if ((curShaderStateFlags & 4) && !emu_InternalGetBlend())
        emu_InternalEnableBlend();

    if (!emu_InternalGetBlend() || !(curEmulatorStateFlags & 0x800000))
        curShaderStateFlags &= ~4;

    if ((curEmulatorStateFlags & 0x8000000) && (curShaderStateFlags & 2))
    {
        curShaderStateFlags |= 8;
        curShaderStateFlags &= ~0x10;
    }
    else
    {
        curShaderStateFlags |= 0x10;
        curShaderStateFlags &= ~8;
    }

    if (curShaderStateFlags & 0x800000)
        curShaderStateFlags &= ~0x1011a44;
}

void EmuShader::ReevaluateLightingFlags(bool hasNormals)
{
    if ((curShaderStateFlags & 2) && hasNormals)
    {
        int numByType[3] = {0, 0, 0};
        for (unsigned int i = 0; i < 8; i++)
        {
            if (GetLight(i)->IsActive())
            {
                unsigned int type = GetLight(i)->GetType();
                SetLightToTypeIndex(GetLight(i), numByType[type]);
                numByType[type]++;
            }
        }

        if (numByType[ELT_DIRECTIONAL] > 0)
        {
            curShaderStateFlags |= 0x2000;
            GetLightByType(ELT_DIRECTIONAL, 0)->SetDirty(true);
        }
        else
            curShaderStateFlags &= ~0x2000;

        if (numByType[ELT_DIRECTIONAL] > 1)
        {
            curShaderStateFlags |= 0x4000;
            GetLightByType(ELT_DIRECTIONAL, 1)->SetDirty(true);
        }
        else
            curShaderStateFlags &= ~0x4000;

        if (numByType[ELT_DIRECTIONAL] > 2 && GetMobileEffectSetting() > 0)
        {
            curShaderStateFlags |= 0x8000;
            GetLightByType(ELT_DIRECTIONAL, 2)->SetDirty(true);
        }
        else
            curShaderStateFlags &= ~0x8000;
    }
    else
        curShaderStateFlags &= ~0xe000;

    if (hasNormals)
        curEmulatorStateFlags &= ~0x10000000;
}

EmuShader::EmuShader(unsigned int flags)
{
    programFlags = flags;
    nextShader = NULL;
    const char *pixelSource;
    const char *vertexSource;
    RQShader::BuildSource(flags, &pixelSource, &vertexSource);
    pCodeHash = HashString(pixelSource);
    vCodeHash = HashString(vertexSource);
    shader = RQCreateShader(strdup(pixelSource), strdup(vertexSource), flags);
    ownsShader = true;
    RegisterShader(flags);
}

EmuShader::EmuShader(const char *pCode, const char *vCode)
{
    programFlags = 0;
    nextShader = NULL;
    shader = RQCreateShader(strdup(pCode), strdup(vCode), 0xffffffff);
    ownsShader = true;
}

EmuShader::~EmuShader()
{
    RQDeleteShader(shader);
}

void EmuShader::Recompile()
{
    const char *pixelSource;
    const char *vertexSource;
    RQShader::BuildSource(programFlags, &pixelSource, &vertexSource);
    pCodeHash = HashString(pixelSource);
    vCodeHash = HashString(vertexSource);
    shader = RQCreateShader(strdup(pixelSource), strdup(vertexSource), programFlags);
    ownsShader = true;
}

void EmuShader::Select(bool isNewSelection)
{
    curSelectedShader = shader;

    RQMatrix *mat = GetCurrentObjectMatrix();
    if (isNewSelection || mat->dirty)
    {
        shader->SetMatrixConstant(SCM_ObjectMatrix, mat->arr);
        mat->dirty = false;
    }
    mat = GetCurrentViewMatrix();
    if (isNewSelection || mat->dirty)
    {
        shader->SetMatrixConstant(SCM_ViewMatrix, mat->arr);
        mat->dirty = false;
    }
    mat = GetCurrentProjectionMatrix();
    if (isNewSelection || mat->dirty)
    {
        shader->SetMatrixConstant(SCM_ProjectionMatrix, mat->arr);
        mat->dirty = false;
    }

    if (programFlags & SHADERFLAG_TEXMATRIX)
    {
        mat = GetCurrentTextureMatrix();
        shader->SetMatrixConstant(SCM_NormalMatrix, mat->arr);
    }

    if (programFlags & 0x1000040)
    {
        float val = emu_GetEnvMapCoefficient();
        if (!(programFlags & 0x20))
            val *= 0.5f;
        shader->SetVectorConstant(SCV_EnvMapCoefficient, &val, 1);
    }

    if (programFlags & 4)
    {
        float val = GetAlphaModulate();
        shader->SetVectorConstant(SCV_AlphaModulate, &val, 1);
    }

    if (programFlags & 0x10000)
        shader->SetVectorConstant(SCV_DetailTilingFactor, &detailTilingFactor, 1);

    if (programFlags & 0x400)
    {
        if (isNewSelection || emu_DistanceFogIsDirty())
        {
            shader->SetVectorConstant(SCV_FogDistances, emu_DistanceFogGetParameters(), 3);
            shader->SetVectorConstant(SCV_FogColor, emu_DistanceFogGetColor(), 3);
            emu_DistanceFogSetDirty(GL_FALSE);
        }
    }

    if (programFlags & SHADERFLAG_WATER)
        shader->SetVectorConstant(SCV_WaterSpecs, waterVars.arr, 3);

    if (programFlags & SHADERFLAG_COLOR2)
        shader->SetVectorConstant(SCV_ColorInterp, &colorInterp, 1);

    if (programFlags & 0x18807c0)
    {
        if (emu_CameraPositionIsDirty() || isNewSelection)
        {
            shader->SetVectorConstant(SCV_CameraPosition, emu_GetCameraPosition(), 3);
            emu_CameraPositionSetDirty(GL_FALSE);
        }
    }

    if (programFlags & 0x180)
    {
        if (isNewSelection || emu_InternalSkinMatricesDirty())
        {
            if (emu_InternalSkinGetVectorCount())
                shader->SetBonesConstant(emu_InternalSkinGetVectorCount(), emu_InternalSkinGetMatrices());
        }
    }

    if (programFlags & 2)
    {
        static const RQVector zero(0.0f, 0.0f, 0.0f, 1.0f);
        static const RQVector one(0.0f, 0.0f, 1.0f, 1.0f);

        if (isNewSelection || GetAmbientLightDirty())
        {
            shader->SetVectorConstant(SCV_AmbientLightColor, GetAmbientLightColor().arr, 3);
            GetAmbientLightDirty() = false;
        }

        if (programFlags & 0x2000)
        {
            EmuLight *light = GetLightByType(ELT_DIRECTIONAL, 0);
            if (isNewSelection || (light && light->IsDirty()))
            {
                if (light)
                {
                    RQVector backLight = light->position * -0.2f;
                    shader->SetVectorConstant(SCV_DirLightDiffuseColor, light->diffuseIntensity.arr, 3);
                    shader->SetVectorConstant(SCV_DirLightDirection, light->position.arr, 3);
                    shader->SetVectorConstant(SCV_DirBackLightDirection, backLight.arr, 3);
                    light->SetDirty(false);
                }
                else
                {
                    shader->SetVectorConstant(SCV_DirLightDiffuseColor, zero.arr, 3);
                    shader->SetVectorConstant(SCV_DirLightDirection, one.arr, 3);
                    shader->SetVectorConstant(SCV_DirBackLightDirection, one.arr, 3);
                }
            }
        }

        if (programFlags & 0x4000)
        {
            EmuLight *light = GetLightByType(ELT_DIRECTIONAL, 1);
            if (isNewSelection || (light && light->IsDirty()))
            {
                if (light)
                {
                    shader->SetVectorConstant(SCV_DirLight2DiffuseColor, light->diffuseIntensity.arr, 3);
                    shader->SetVectorConstant(SCV_DirLight2Direction, light->position.arr, 3);
                    light->SetDirty(false);
                }
                else
                {
                    shader->SetVectorConstant(SCV_DirLight2DiffuseColor, zero.arr, 3);
                    shader->SetVectorConstant(SCV_DirLight2Direction, one.arr, 3);
                }
            }
        }

        if (programFlags & 0x8000)
        {
            EmuLight *light = GetLightByType(ELT_DIRECTIONAL, 2);
            if (isNewSelection || (light && light->IsDirty()))
            {
                if (light)
                {
                    shader->SetVectorConstant(SCV_DirLight3DiffuseColor, light->diffuseIntensity.arr, 3);
                    shader->SetVectorConstant(SCV_DirLight3Direction, light->position.arr, 3);
                    light->SetDirty(false);
                }
                else
                {
                    shader->SetVectorConstant(SCV_DirLight3DiffuseColor, zero.arr, 3);
                    shader->SetVectorConstant(SCV_DirLight3Direction, one.arr, 3);
                }
            }
        }

        if (isNewSelection || GetMaterialDirty())
        {
            if (!(programFlags & 8))
                shader->SetVectorConstant(SCV_MaterialEmissive, GetMaterialParameter(GL_EMISSION).arr, 4);
            shader->SetVectorConstant(SCV_MaterialAmbient, GetMaterialParameter(GL_AMBIENT).arr, 4);
            if (programFlags & 0xe000)
                shader->SetVectorConstant(SCV_MaterialDiffuse, GetMaterialParameter(GL_DIFFUSE).arr, 4);
            SetMaterialDirty(false);
        }
    }

    if (isNewSelection && (programFlags & 0x200))
    {
        float ambient[4] = {1.0f, 1.0f, 1.0f, (programFlags & 4) ? GetAlphaModulate() : 1.0f};
        shader->SetVectorConstant(SCV_AmbientLightColor, (const float *)&DirectionalLightColourFromDay, 3);
        shader->SetVectorConstant(SCV_MaterialAmbient, ambient, 4);
    }

    if ((isNewSelection || GetGlobalColorDirty()) && !(curEmulatorStateFlags & 0x800000))
    {
        shader->SetColorAttribute(GetGlobalColor().arr);
        GetGlobalColorDirty() = false;
    }
}

void emu_ShaderGetCurSource(char *pSource, char *vSource)
{
    if (curAssignedShader)
    {
        const char *p, *v;
        RQShader::BuildSource(curAssignedShader->GetFlags(), &p, &v);
        strcpy(pSource, p);
        strcpy(vSource, v);
    }
    else
    {
        strcpy(pSource, "N/A");
        strcpy(vSource, pSource);
    }
}

GLuint *emu_ShaderListGetList(GLuint *outCount)
{
    *outCount = 0;
    for (int i = 0; i < 256; i++)
    {
        for (EmuShader *curShader = EmuShader::ShaderCloset[i]; curShader; curShader = curShader->nextShader)
            (*outCount)++;
    }
    GLuint *ret = (GLuint *)malloc(*outCount * sizeof(GLuint));
    GLuint *cur = ret;
    for (int i = 0; i < 256; i++)
    {
        for (EmuShader *curShader = EmuShader::ShaderCloset[i]; curShader; curShader = curShader->nextShader)
            *cur++ = curShader->programFlags;
    }
    return ret;
}

void emu_ShaderListCompile(GLuint *buffer, GLuint count)
{
    if (!ShaderClosetInitialized)
        InitializeShaderCloset();

    bool wasBlendEnabled = emu_InternalGetBlend();
    for (GLuint i = 0; i < count; i++)
    {
        GLuint flags = buffer[i];
        unsigned int bucket = flags & 0xff;
        EmuShader *shader = EmuShader::ShaderCloset[bucket];
        while (shader)
        {
            if (shader->programFlags == flags)
                break;
            shader = shader->nextShader;
        }
        if (shader == NULL)
        {
            shader = new EmuShader(flags);
            shader->nextShader = EmuShader::ShaderCloset[bucket];
            EmuShader::ShaderCloset[bucket] = shader;
            shader->Select(true);
            for (int j = 0; j < 3; j++)
            {
                switch (j)
                {
                case 0:
                    emu_InternalDisableBlend();
                    break;
                case 1:
                    emu_InternalEnableBlend();
                    EMU_QUEUE2(rqBlendFunc, int, 4, int, 5)
                    break;
                case 2:
                    EMU_QUEUE2(rqBlendFunc, int, 1, int, 1)
                    break;
                }
                emu_glBegin(GL_TRIANGLE_STRIP);
                emu_glVertex3f(-1.0f, 0.0f, 0.0f);
                emu_glTexCoord2f(0.0f, 1.0f);
                emu_glVertex3f(1.0f, 0.0f, 0.0f);
                emu_glTexCoord2f(1.0f, 1.0f);
                emu_glVertex3f(-1.0f, 0.0f, 0.0f);
                emu_glTexCoord2f(0.0f, 0.0f);
                emu_glEndInternal();
            }
        }
    }

    if (wasBlendEnabled)
    {
        emu_InternalEnableBlend();
        EMU_QUEUE2(rqBlendFunc, int, 4, int, 5)
    }
    else
        emu_InternalDisableBlend();
}

void emu_ShutdownShaders()
{
    for (int i = 0; i < 256; i++)
    {
        EmuShader *curShader = EmuShader::ShaderCloset[i];
        while (curShader)
        {
            EmuShader *nextShader = curShader->nextShader;
            delete curShader;
            curShader = nextShader;
        }
        EmuShader::ShaderCloset[i] = NULL;
    }
}
