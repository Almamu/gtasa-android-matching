#include "Maths.h"

float CMaths::ms_SinTable[256];

void CMaths::InitMathsTables()
{
    for (int32 i = 0; i < 256; i++)
        ms_SinTable[i] = Sin(i * (TWOPI / 256.0f));
}
