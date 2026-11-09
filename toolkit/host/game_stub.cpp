// The game, stubbed for the host test program: a frame counter and a clock that advance one frame at a time, at the
// game's 30 frames per second. The fake pools, player and drawing record join as the interface needs them (US1).
#include "game_stub.h"

#include "../api/game.h"

namespace
{

int32_t g_frame;

}  // namespace

namespace gta_toolkit
{
namespace host
{

void AdvanceFrame()
{
    g_frame++;
}

}  // namespace host

namespace game
{

int32_t FrameCounter()
{
    return g_frame;
}

int32_t TimeMs()
{
    return g_frame * 1000 / 30;
}

}  // namespace game
}  // namespace gta_toolkit
