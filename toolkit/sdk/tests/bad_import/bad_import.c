/* Imports a function the game doesn't have: refused at load, before any of its code runs. */
#include "gta_mod.h"

__attribute__((import_module("gta"), import_name("no_such_function"))) int32_t no_such_function(void);

void on_frame(void)
{
    no_such_function();
}
