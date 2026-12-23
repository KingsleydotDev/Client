#pragma once
#include "game/game.hpp"

namespace progression
{
	constexpr std::uintptr_t modified_marker_address = 0x1160DFAC;
	constexpr std::uint32_t modified_marker = 0x50525343;

	inline bool stats_loaded()
	{
		return *reinterpret_cast<const unsigned char*>(game::game_offset(0x116101C8)) != 0;
	}

	inline bool leaderboards_blocked()
	{
		return stats_loaded()
			&& *reinterpret_cast<const std::uint32_t*>(game::game_offset(modified_marker_address)) == modified_marker;
	}
}
