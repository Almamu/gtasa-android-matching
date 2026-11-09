// What the interface's functions need from the game. The game builds implement it with the game's own code (names
// from src/ and the DWARF); the host test program with its stub (toolkit/host/game_stub.cpp). Kept small and
// game-neutral, so toolkit/api's checks are the same in both.
#pragma once

#include <stdint.h>

namespace gta_toolkit
{
namespace game
{

// The game's frame counter (CTimer::m_FrameCounter).
int32_t FrameCounter();

// Game time in milliseconds (CTimer::m_snTimeInMilliseconds).
int32_t TimeMs();

}  // namespace game
}  // namespace gta_toolkit
