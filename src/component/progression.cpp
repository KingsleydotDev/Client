#include <std_include.hpp>
#include "loader/component_loader.hpp"
#include "component/engine/console/command.hpp"
#include "component/engine/console/console.hpp"
#include "component/utils/scheduler.hpp"
#include "game/game.hpp"
#include "component/progression.hpp"
#include <charconv>

namespace progression
{
	struct rank_info
	{
		const char* id;
		const char* name;
		int min_xp;
	};

	constexpr rank_info ranks[] = {
		{"PVT", "Private", 0},
		{"PFC", "Private First Class", 100},
		{"LCPL", "Lance Corporal", 400},
		{"CPL", "Corporal", 1000},
		{"SGT", "Sergeant", 2000},
		{"SSGT", "Staff Sergeant", 3500},
		{"GYSGT", "Gunnery Sergeant", 5500},
		{"MSGT", "Master Sergeant", 8000},
		{"MGYSGT", "Master Gunnery Sergeant", 11000},
		{"2NDLT", "Second Lieutenant", 15500},
		{"1STLT", "First Lieutenant", 21500},
		{"CAPT", "Captain", 29500},
		{"MAJ", "Major", 40000},
		{"LTCOL", "Lieutenant Colonel", 53500},
		{"COL", "Colonel", 70500},
		{"BGEN", "Brigadier General", 94500},
		{"MAJGEN", "Major General", 125500},
		{"LTGEN", "Lieutenant General", 167500},
		{"GEN", "General", 233000},
	};
	constexpr int rank_count = static_cast<int>(std::size(ranks));

	struct buyable_item
	{
		int type;
		char name[32];
		int cost;
		char cost_text[32];
		int unlock_index;
		int attachments;
	};
	static_assert(sizeof(buyable_item) == 0x50);
	static_assert(offsetof(buyable_item, cost) == 0x24);
	static_assert(offsetof(buyable_item, unlock_index) == 0x48);
	constexpr int max_items = 128;
	constexpr int ownership_bits = 128;

	template <typename T>
	T* at(const std::uintptr_t address)
	{
		return reinterpret_cast<T*>(game::game_offset(address));
	}

	bool outside_match(const char* command)
	{
		const int state = *at<const int>(0x111F45F8);
		if (state <= 1 || state == 6) return true;
		console::error("%s: leave the current match first.\n", command);
		return false;
	}

	void set_stat(const int index, const int value)
	{
		const auto function = game::game_offset(0x102402D0);
		__asm
		{
			push value
			mov esi, index
			xor eax, eax
			call function
			add esp, 4
		}
	}

	int rank_for_xp(const int xp)
	{
		int rank = 0;
		while (rank + 1 < rank_count && xp >= ranks[rank + 1].min_xp) ++rank;
		return rank;
	}

	int parse_rank(const std::string& text)
	{
		for (int i = 0; i < rank_count; ++i)
			if (!_stricmp(text.c_str(), ranks[i].id)) return i;
		int level = 0;
		const auto* end = text.data() + text.size();
		const auto parsed = std::from_chars(text.data(), end, level);
		return parsed.ec == std::errc{} && parsed.ptr == end && level >= 1 && level <= rank_count ? level - 1 : -1;
	}

	int rank_xp_index(const char* command)
	{
		if (!stats_loaded())
		{
			console::error("%s: player stats are not loaded yet.\n", command);
			return -1;
		}
		const auto index = at<const unsigned>(0x11634E08)[4];
		if (index < 2000 || index >= 3498)
		{
			console::error("%s: the RANKXP stat mapping is not available.\n", command);
			return -1;
		}
		return static_cast<int>(index);
	}

	int rank_xp(const int index)
	{
		return at<const int>(0x1160A844)[index];
	}

	void set_rank(const int index, const int target)
	{
		const int xp = rank_xp(index);
		if (xp == ranks[target].min_xp)
		{
			console::info("Rank is already %d %s (%d XP).\n", target + 1, ranks[target].name, xp);
			return;
		}
		*at<std::uint32_t>(modified_marker_address) = modified_marker;
		set_stat(index, ranks[target].min_xp);
		command::execute("uploadStats");
		console::info("Rank set to %d %s (%d XP). To restore the previous XP: statset %d %d; uploadStats\n",
			target + 1, ranks[target].name, ranks[target].min_xp, index, xp);
		console::info("Leaderboard uploads are now disabled for this profile until its stats are reset.\n");
	}

	void rank_command(const command::params& args)
	{
		const int index = rank_xp_index("rank");
		if (index < 0) return;
		const int xp = rank_xp(index);

		if (args.size() < 2)
		{
			const int current = rank_for_xp(xp);
			console::info("Current rank: %d %s (%s), %d XP\nusage: rank <1-%d or abbreviation>\n",
				current + 1, ranks[current].name, ranks[current].id, xp, rank_count);
			for (int i = 0; i < rank_count; ++i)
				console::info("  %2d  %-7s %s (%d XP)\n", i + 1, ranks[i].id, ranks[i].name, ranks[i].min_xp);
			return;
		}

		const int target = args.size() == 2 ? parse_rank(args[1]) : -1;
		if (target < 0)
		{
			console::error("rank: expected 1-%d or an abbreviation; run rank without arguments for the list.\n", rank_count);
			return;
		}
		if (outside_match("rank")) set_rank(index, target);
	}

	void unlock_all_command()
	{
		const auto* profile = at<const unsigned char>(0x115FA8C8);
		if (!profile[0] || profile[1])
		{
			console::error("unlockall: the player profile is not ready.\n");
			return;
		}
		const int count = *at<const int>(0x11A76538);
		if (count <= 0 || count > max_items)
		{
			console::error("unlockall: the weapon store item list is not loaded.\n");
			return;
		}
		const int index = rank_xp_index("unlockall");
		if (index < 0 || !outside_match("unlockall")) return;

		const auto* items = at<const buyable_item>(0x12A87150);
		auto* owned = at<std::uint32_t>(0x115FB4E0);
		int unlocked = 0;
		for (int i = 0; i < count; ++i)
		{
			const int bit = items[i].unlock_index;
			if (bit < 0 || bit >= ownership_bits) continue;
			const auto mask = 1u << (bit & 31);
			if (owned[bit >> 5] & mask) continue;
			owned[bit >> 5] |= mask;
			++unlocked;
		}
		if (unlocked)
		{
			*at<unsigned char>(0x115FB435) = 1;
			game::GamerProfile_UpdateProfileFromDvars(0, 1);
		}
		console::info("Unlocked %d of %d weapon store items.\n", unlocked, count);

		if (rank_xp(index) < ranks[rank_count - 1].min_xp) set_rank(index, rank_count - 1);
		else console::info("Already at the maximum rank.\n");
	}

	class component final : public component_interface
	{
	public:
		void post_load() override
		{
			scheduler::once([]
			{
				command::add("rank", rank_command);
				command::add("unlockall", unlock_all_command);
			}, scheduler::main);
		}
	};
}

REGISTER_COMPONENT(progression::component)
