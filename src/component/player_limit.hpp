#pragma once

namespace player_limit
{
	// Player numbers of the running match are below this: 12, or 63 if its sv_maxclients is above 12
	int max_players();

	// The highest sv_maxclients: 63, or 12 if the game's code was not the expected one
	int capacity();

	// The cgame client info (2400 bytes for each player). It is moved, so its address
	// 0x12A7E8EC must not be used directly. Works before and after this component's post_load.
	std::uintptr_t cgame_client_info();
}
