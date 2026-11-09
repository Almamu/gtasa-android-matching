/* A new mod: copy this folder, change mod.toml's id and name, then build it with
 *   nix-shell toolkit/sdk/shell.nix --run 'toolkit/sdk/build-mods.sh --mod path/to/your/mod'
 * and put the .gtamod it writes in the game's mods folder (docs/modding.md). */
#include "gta_mod.h"

int32_t on_init(void)
{
    gta_log_str("my mod: loaded");
    return 0; /* anything else disables the mod */
}

void on_frame(void)
{
    /* every game frame */
}
