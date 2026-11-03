#include "stubbedgl.h"
#include "emuinternal.h"
#include "emushader.h"
#include "../rq/RQMatrix.h"
#include "../rq/RQShader.h"
#include "../rq/RQVector.h"

EmuShader *EmuShader::curCustomShader = NULL;

GLvoid *emu_CustomShaderCreate(const char *pixelCode, const char *vertexCode)
{
    return new EmuShader(pixelCode, vertexCode);
}

void emu_CustomShaderDelete(GLvoid *toDelete)
{
    delete (EmuShader *)toDelete;
}

void emu_CustomShaderSet(GLvoid *withShader)
{
    EmuShader::SetCustomShader((EmuShader *)withShader);
    curAssignedShader = NULL;
    if (withShader)
        EmuShader::curSelectedShader = ((EmuShader *)withShader)->GetShader();
}

GLvoid *emu_GetCustomShader()
{
    return EmuShader::curCustomShader;
}

void emu_CustomShaderUniform(GLvoid *withShader, unsigned int id, int numFloats, GLfloat *floatData)
{
    RQShader *shader = ((EmuShader *)withShader)->GetShader();
    shader->SetVectorConstant((RQShaderVectorConstantID)id, floatData, numFloats);
}

RQVector waterVars(0.0f, 0.0f, 0.0f, 1.0f);

void emu_SetWater(GLboolean enabled)
{
    if (enabled)
        curShaderStateFlags |= 0x80000;
    else
        curShaderStateFlags &= ~0x80000;
}

// The water shader's constants: the animation time, and two fixed factors (1/90 and 0.65)
void emu_SetWaterTime(float val)
{
    waterVars.x = val;
    waterVars.y = 1.0f / 90.0f;
    waterVars.z = 0.65f;
}

float colorInterp;

void emu_SetSecondVertexColor(GLboolean enabled, GLfloat interpAmt)
{
    if (enabled)
    {
        curShaderStateFlags |= 0x100000;
        colorInterp = interpAmt;
    }
    else
        curShaderStateFlags &= ~0x100000;
}

// values is a column-major 4x4 GL matrix. Only its 2D affine part goes into the current texture matrix: the x and y
// rows of the first two columns and of the translation (values[12], values[13]); the rest stays the identity
void emu_SetTextureMatrixEnabled(float *values, GLboolean with)
{
    if (with)
    {
        curShaderStateFlags |= 0x2000000;

        RQMatrix *mat = GetCurrentTextureMatrix();
        *mat = RQMatrix::Identity;
        mat->f11 = values[0];
        mat->f21 = values[1];
        mat->f12 = values[4];
        mat->f22 = values[5];
        mat->f13 = values[12];
        mat->f23 = values[13];
    }
    else
        curShaderStateFlags &= ~0x2000000;
}
