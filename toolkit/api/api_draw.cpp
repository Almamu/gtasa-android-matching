// Drawing (contracts/mod-abi.md "Drawing"): text from a mod's on_render only, at screen-height fractions, so it lands
// in the same place at every resolution.
#include "api.h"

#include "../core/hooks.h"
#include "../core/mod.h"
#include "game.h"
#include "registry.h"

#include <math.h>

namespace gta_toolkit
{

namespace
{

// at most this many draw_text calls per on_render
const uint32_t kMaxDrawCalls = 64;
// and this many characters per call (longer text is cut)
const uint32_t kMaxDrawChars = 255;

}  // namespace

int32_t Import_draw_text(wasm_exec_env_t execEnv, float x, float y, float size, uint32_t rgba, uint32_t text,
                         uint32_t len)
{
    Mod *mod = CallingMod(execEnv);
    if (!mod || hooks::DrawingMod() != mod)
        return -3;  // only from on_render
    if (++mod->drawCalls > kMaxDrawCalls)
        return -4;
    const char *bytes = (const char *)ModRange(execEnv, text, len);
    if (!bytes || !isfinite(x) || !isfinite(y) || !isfinite(size) || size <= 0.0f || size > 1.0f)
        return -2;
    char ascii[kMaxDrawChars + 1];
    uint32_t n = len < kMaxDrawChars ? len : kMaxDrawChars;
    for (uint32_t i = 0; i < n; i++)
    {
        unsigned char c = (unsigned char)bytes[i];
        ascii[i] = c >= 0x20 && c < 0x7f ? (char)c : '?';
    }
    ascii[n] = 0;
    game::DrawText(x, y, size, rgba, ascii);
    return 0;
}

float Import_screen_aspect(wasm_exec_env_t)
{
    return game::ScreenAspect();
}

}  // namespace gta_toolkit
