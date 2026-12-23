#pragma once

#include <cstdint>

namespace botlib
{
	bool active();
	bool think(std::uintptr_t client);
	void add_bots(int count);
	void remove_bots();
}
