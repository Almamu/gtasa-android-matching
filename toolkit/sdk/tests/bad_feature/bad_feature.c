/* Built with SIMD, outside the pinned feature set (research R11): refused at load, before any of its code runs (US2,
 * T041). */
#include "gta_mod.h"

typedef float v4 __attribute__((vector_size(16)));
volatile v4 a, b;

int32_t on_init(void)
{
    a = a * b + a;
    return 0;
}
