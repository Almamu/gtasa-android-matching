/* Exports on_render with an argument it doesn't have: refused at load (T030). */
#include <stdint.h>

__attribute__((export_name("on_render"))) void wrong_render(int32_t x)
{
    (void)x;
}
