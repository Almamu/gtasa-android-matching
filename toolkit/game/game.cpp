// toolkit/api/game.h from the game's own code, the same in every game build (src/'s names).
#include "../api/game.h"

#include "Code/Core/Timer.h"

namespace gta_toolkit
{
namespace game
{

int32_t FrameCounter()
{
    return (int32_t)CTimer::m_FrameCounter;
}

int32_t TimeMs()
{
    return (int32_t)CTimer::m_snTimeInMilliseconds;
}

}  // namespace game
}  // namespace gta_toolkit
