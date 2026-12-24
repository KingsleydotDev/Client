#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "component/engine/console/console.hpp"
#include "component/utils/scheduler.hpp"
#include "game/game.hpp"
#include "player_limit.hpp"

#include <utils/hook.hpp>
#include <utils/io.hpp>
#include <utils/nt.hpp>

// Lets sv_maxclients of jb_mp_s.dll 1.1 go up to 63 (default 12, as before).
// Per-client arrays move to larger blocks; the DLL's own
// relocation table lists every absolute reference, so none can be missed.
// The larger blocks are always in use. What depends on the number of players (bounds, first corpse, bits on the
// wire) has two values, the stock one and the one for 63, and set_format switches all of them together:
// a server when it starts a map, a client when it receives the game state. Up to 12 players everything on the
// wire is stock, so games with unmodified clients and servers keep working.
namespace player_limit
{
	constexpr std::uint32_t stock_limit = 12;
	constexpr std::uint32_t limit = 63; // fits the imm8 operands and 6 bit player numbers
	constexpr std::uint32_t client_size = 0xA8314;
	constexpr std::uint32_t gclient_size = 0x34C0;
	constexpr std::uint32_t client_info_size = 2400;
	constexpr std::uint32_t client_info_offset = 0x2733C; // in bgs_t; the array ends the struct
	constexpr std::uint32_t client_state_size = 176;
	constexpr std::uint32_t snapshot_size = 0x27274; // cgame snapshot_t
	constexpr std::uint32_t snapshot_clients_offset = 0x26A30;

	constexpr std::uint32_t server_bgs = 0x11A05FE8, cgame_bgs = 0x12A575B0, cgame = 0x129FE8C0;

	static bool available = false;		// the blocks are in use
	static bool large_format = false;	// the running match uses the values for 63 players

	// Last byte of `cmp <player number>, 0Ch`: the number was read from playerState +0xE8, entityState +0xA0,
	// or a cgame entity. Weapon state comparisons with 12 look alike and are not in this list.
	constexpr std::uint32_t player_number_bounds[]
	{
		0x1015CE10, 0x1019C182, 0x101D912D, 0x101DA06E, 0x101DE635, 0x101E199A, 0x101E41D4, 0x101E776A,
		0x101E8ADC, 0x101E8B60, 0x101EBC53, 0x101F8471, 0x101FC020, 0x101FCB7D, 0x101FD16F, 0x101FD47E,
		0x101FD65C, 0x101FD953, 0x101FDF14, 0x101FE12C, 0x101FE22A, 0x101FE876, 0x101FE94A, 0x101FE9AA,
		0x101FEA2A, 0x101FEA9A, 0x101FEAFA, 0x101FEB4A, 0x101FEBAA, 0x101FEC4C, 0x101FECAC, 0x101FF33C,
		0x101FF3AC, 0x101FF4F3, 0x102008DE, 0x102009A5, 0x10200FED, 0x1020196A, 0x10201C64, 0x1020221C,
		0x1020238C, 0x102033B8, 0x102035C4, 0x102036D5, 0x10203845, 0x10203F2B, 0x102040A4, 0x10204624,
		0x102052E6, 0x1020632B, 0x1020641C, 0x1020715B, 0x10207BF1, 0x10207CB4, 0x1020C7AA, 0x1020D6F7,
		0x10281D17, 0x10284673, 0x1029D5EE, 0x102B1134, 0x102B20CA, 0x102B844B, 0x102BC157, 0x10421DDD,
		0x10422364, 0x10446B81,
		0x10302C9C, // CL_GetSnapshot, cmp ebp
		// player under the crosshair, score rows, then animation code that tests an entity number at +8
		0x10285249, 0x1028B873, 0x1028BB31, 0x10330213, 0x103309AA, 0x10330D75, 0x10334105, 0x10334175,
		0x10334258, 0x1033436F, 0x10334451, 0x103357B3, 0x10335ACD, 0x103377C4, 0x10337EBD, 0x1033811A,
		0x1043A1CE, 0x1043C5E1, 0x10434CC8, 0x10434F4D, 0x10434FC8,
	};

	// Maximum (push 0Ch) of the five sv_maxclients registrations. The default behind it stays 12.
	constexpr std::uint32_t max_clients_maximum[]{ 0x101AB258, 0x102F5CC9, 0x102F5D40, 0x102F5EB9, 0x102F7374 };
	constexpr std::uint32_t max_clients_flags = 0x102F736F, stock_max_clients_flags = 0x1004; // in SV_Init

	// CG_ParseServerInfo: the server's sv_maxclients (0x113F60D0) as the size of the online session
	constexpr std::uint32_t session_max_clients[]{ 0x1028BE5C, 0x1028BEAA };

	// entityState clientNum in 13 net field tables: 5 bits
	constexpr std::uint32_t client_num_bits[]{ 0x104BDCB8, 0x104BE0A8, 0x104BE658, 0x104BEAB8, 0x104BED98, 0x104BF268, 0x104BF968,
		0x104BFBA8, 0x104BFF08, 0x104C03D8, 0x104C0858, 0x104C0E18, 0x104C10B8 };

	// imm8 4: client number in snapshot deltas (0x10445F30 writes; CL_ParseSnapshot and the killcam archive 0x102F1F10 read)
	constexpr std::uint32_t delta_client_bits[]{ 0x10446003, 0x10446044, 0x1030CBB9, 0x102F2200, 0x102F2625 };

	// The body queue: corpses are the entities behind the players. With 63 players someone dies about five
	// times a second, and six slots took bodies away while they were still falling. Sixteen is also the
	// number of ragdolls the engine simulates at once (0x101D3B50).
	constexpr std::uint32_t stock_corpse_count = 6, corpse_count = 16;
	constexpr std::uint32_t server_corpses = 0x11A38354, server_corpse_size = 2416;
	constexpr std::uint32_t client_corpses = 0x113F7424, client_corpse_tree = 0x820; // client_info_size each
	constexpr std::uint32_t corpse_queue_length = 0x1018DDD4; // imm32 6
	constexpr std::uint32_t server_corpse_ends[]{ 0x101AAE08, 0x101AC1BC, 0x1016B07D, 0x1016B0AC, 0x1016B5CC, 0x1016B62D, 0x1016B750, 0x101AD25B };
	constexpr std::uint32_t client_corpse_ends[]{ 0x102BD271, 0x102BDE5C };
	constexpr std::uint32_t first_corpse[]{ 0x1015F759, 0x1018DDC8, 0x10292863, 0x102B84A5, 0x1044A873 }; // imm8 12
	constexpr std::uint32_t minus_first_corpse = 0x102B2F4C; // disp8 -12
	constexpr std::uint32_t corpse_info_minus_players[]{ 0x1044AAAB, 0x1044AAB7, 0x1044AABD }; // cgame corpse info - 12 * 2400

	// The killcam archive ring holds 144 players of 13008 bytes. Eight times as many keeps the compiled
	// modulo (multiply by 1/144, shift) usable: only its shifts change.
	constexpr std::uint32_t archive = 0x1282AB34, archive_entry = 13008, archive_count = 144, archive_shift = 3;
	constexpr std::uint32_t archive_divisors[]{ 0x102EE66C, 0x102F216E, 0x102F2276, 0x102F237C, 0x102F2F8E, 0x102F305A };
	constexpr std::uint32_t archive_ages[]{ 0x102EE5B3, 0x102F1FDB }; // imm32 -144
	constexpr std::uint32_t archive_sar[]{ 0x102EEB1D, 0x102F22B0, 0x102F23A0, 0x102F2686 };
	constexpr std::uint32_t archive_shl[]{ 0x102EEB2A, 0x102F22C1, 0x102F23B0, 0x102F2693 };

	// Entities sent in snapshots: a ring shared by all players
	constexpr std::uint32_t sent_entities = 0x11CA5DA0, sent_entity_size = 284, sent_entity_count = 0x7E00, sent_entity_factor = 4;
	constexpr std::uint32_t sent_entity_counts[]{ 0x102F5E89, 0x102F5EFB };

	// Compares with an address inside a moved block that is really the end of the array in front of it
	constexpr std::uint32_t foreign_ends[]{ 0x101AC900, 0x101AAE08, 0x101AC1BC, 0x1016B07D, 0x1016B0AC, 0x1016B5CC, 0x1016B62D, 0x1016B750, 0x101AD25B };

	// SV_SetConfigstring calls for the voice address, NAT type and XUID of a player. The strings are three
	// blocks of twelve in front of the hint strings, so players from 12 on must not have any.
	constexpr std::uint32_t voice_string_calls[][3]{ { 0x102EF83C, 0x102EFA07, 0x1045A4AF }, { 0x102EF7B3, 0x102EFA15, 0x1045A4BD }, { 0x102EF85B, 0x102EF9F9, 0x1045A4A1 } };

	// cmp reg, <end of the client info array + field>
	constexpr std::uint32_t server_loop_ends[]{ 0x101AC15C, 0x101AADD2, 0x101AC18C, 0x101AAECE };
	constexpr std::uint32_t cgame_loop_ends[]{ 0x10322C80, 0x1030C7EA, 0x10280DCE, 0x102BD211, 0x102BDDFE, 0x102BD241, 0x101FD0BE };

	// [cgArray + n*2400 + disp32]: not in the relocation table
	constexpr std::uint32_t cgame_relative_info[]{ 0x10279B55, 0x10279B5D, 0x10279B64, 0x10281D57, 0x1028508C, 0x102852E0, 0x102852F3, 0x1028BB0F,
		0x1028BB19, 0x1028BB62, 0x102B15E5, 0x102B17D2, 0x102B1AE8, 0x102B2D1C, 0x102B2D4B, 0x102B65E3, 0x102B87D9, 0x102B87DF, 0x102B880D, 0x102B8817,
		0x10283874, 0x10285092, 0x102B1616, 0x102B1747, 0x102B179F, 0x102B17F9, 0x102B18A4, 0x102B18EC, // names, clan tags
		0x102B1B65, 0x102B1B88, 0x102B1BB0 /* animation ids in the header of the same bgs_t */ };

	// [snapshot + n*176 + 26A30h, 26A34h or 26AC4h]
	constexpr std::uint32_t snapshot_client_refs[]{ 0x10302CB0, 0x1044A4F2, 0x1044A4F9, 0x1044AD0C, 0x1044B317, 0x10281452, 0x102CA646, 0x102CA687,
		0x10281955, 0x1029C5C7, 0x1029CA5C };
	constexpr std::uint32_t snapshot_client_fields[]{ 0, 4, 0x94 };

	// Client arrays with one element per player. The last four are part of cg_t; some code reaches them from cgArray.
	constexpr std::uint32_t compass_actors = 0x114937D0, name_fades = 0x11493238, scores = 0x12A57014;
	constexpr std::uint32_t positions = cgame + 0x560A0, velocities = cgame + 0x56130, position_times = cgame + 0x561C0;
	constexpr std::uint32_t clears_of_40[]{ 0x102808C1, 0x102C1994, 0x102C2247, 0x1028B91C, 0x1028C7F9 };
	constexpr std::uint32_t clears_of_12[]{ 0x10282AD1, 0x102C2282 };

	// A value in the game's code or data that depends on the number of players
	struct count_site { std::uintptr_t place; std::uint32_t size, stock, large; };
	static std::vector<count_site> count_sites;
	static std::uint32_t player_entities_end{}; // for the replaced loop in G_FreeEntity

	static std::uint8_t* new_server_bgs{};
	static std::uint8_t* new_cgame_bgs{};
	static std::uint8_t* new_snapshots{};
	static std::uint8_t* new_clients{};
	static std::uint8_t send_flags[limit + 1]{};
	constexpr std::uint32_t cgame_bgs_bytes = client_info_offset + limit * client_info_size;
	constexpr std::uint32_t new_snapshot_size = snapshot_size + limit * client_state_size;

	static std::uint8_t* reserve(const std::size_t size)
	{
		// Room on both sides: stock code strays a little outside some of these arrays, for example
		// 0x10213472 writes animation -10 in front of bgs_t, which is harmless where the array used to be.
		constexpr std::size_t margin = 0x10000;
		auto* const block = VirtualAlloc(nullptr, size + 2 * margin, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
		if (!block) throw std::runtime_error("player_limit: out of address space");
		return static_cast<std::uint8_t*>(block) + margin;
	}

	static std::uint8_t *new_cg_arrays{}, *new_gclients{}, *new_snapshot_clients{}, *new_small_arrays{}, *new_archive{};
	static std::uint8_t *new_sent_entities{}, *new_player_tables{}, *new_client_arrays{}, *new_server_corpses{}, *new_client_corpses{};
	constexpr std::uint32_t cg_arrays_bytes = 0x3000; // scores, positions, velocities, times at 0x1000 intervals

	static std::uint32_t read32(const std::uintptr_t address) { return *reinterpret_cast<const std::uint32_t*>(address); }

	static void add_count_site(const std::uintptr_t place, const std::uint32_t size, const std::uint32_t stock, const std::uint32_t large)
	{
		count_sites.push_back({ place, size, stock, large });
	}

	static std::uint32_t player_entities_end_for(const std::uint32_t players)
	{
		return static_cast<std::uint32_t>(game::game_offset(0x11961F80 + 0x184)) + players * 0x290;
	}

	static void set_format(const bool large)
	{
		for (const auto& site : count_sites)
		{
			const auto value = large ? site.large : site.stock;
			if (site.size == 1) utils::hook::set<std::uint8_t>(site.place, static_cast<std::uint8_t>(value));
			else utils::hook::set<std::uint32_t>(site.place, value);
		}
		player_entities_end = player_entities_end_for(large ? limit : stock_limit);
		if (large != large_format) console::info("player_limit: format for %u players\n", large ? limit : stock_limit);
		large_format = large;
	}

	// Offset of the 32 bit operand holding `value` inside the instruction at `address`, or 0
	static std::uint32_t operand_at(const std::uint32_t address, const std::uint32_t value)
	{
		for (std::uint32_t i = 1; i <= 7; ++i)
			if (read32(game::game_offset(address) + i) == value) return i;
		return 0;
	}

	static std::uint32_t snapshot_field(const std::uint32_t address)
	{
		for (const auto field : snapshot_client_fields) if (operand_at(address, snapshot_clients_offset + field)) return field;
		throw std::runtime_error("player_limit: snapshot reference not found");
	}

	// Operand and field (0 or 4) of a compare with the end of the server's corpse array; operand 0 if there is none
	struct corpse_end { std::uint32_t operand, field; explicit operator bool() const { return operand != 0; } };
	static corpse_end server_corpse_end(const std::uint32_t address)
	{
		for (const auto field : { 0u, 4u })
			if (const auto operand = operand_at(address, static_cast<std::uint32_t>(game::game_offset(server_corpses + stock_corpse_count * server_corpse_size + field))))
				return { operand, field };
		return { 0, 0 };
	}

	static std::string stock_module{};

	static void load_stock_module()
	{
		const utils::nt::library module(reinterpret_cast<HMODULE>(game::game_offset(0x10000000)));
		if (!utils::io::read_file(module.get_path(), &stock_module) || stock_module.empty())
			throw std::runtime_error("player_limit: jb_mp_s.dll could not be read");
	}

	static std::uint32_t stock_value(const IMAGE_NT_HEADERS32* nt, const std::uint32_t rva)
	{
		const auto* const sections = IMAGE_FIRST_SECTION(nt);
		for (std::uint32_t i = 0; i < nt->FileHeader.NumberOfSections; ++i)
		{
			const auto offset = rva - sections[i].VirtualAddress;
			if (rva < sections[i].VirtualAddress || offset >= sections[i].SizeOfRawData) continue;
			const auto at = static_cast<std::size_t>(sections[i].PointerToRawData) + offset;
			if (at + sizeof(std::uint32_t) > stock_module.size()) break;
			std::uint32_t value{};
			std::memcpy(&value, stock_module.data() + at, sizeof(value));
			return value;
		}
		throw std::runtime_error("player_limit: reference outside jb_mp_s.dll");
	}

	struct range { std::uint32_t begin; std::uint32_t size; std::uint8_t* target; };

	static void move_ranges(const std::vector<range>& ranges)
	{
		auto* const base = reinterpret_cast<std::uint8_t*>(game::game_offset(0x10000000));
		const auto* const nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
		const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
		std::vector<std::uint32_t> counts(ranges.size());
		for (std::uint32_t at = 0; at < directory.Size;)
		{
			const auto* const block = reinterpret_cast<const IMAGE_BASE_RELOCATION*>(base + directory.VirtualAddress + at);
			if (!block->SizeOfBlock) break;
			const auto* const entries = reinterpret_cast<const std::uint16_t*>(block + 1);
			for (std::uint32_t i = 0; i < (block->SizeOfBlock - sizeof(*block)) / 2; ++i)
			{
				if (entries[i] >> 12 != IMAGE_REL_BASED_HIGHLOW) continue;
				const auto rva = block->VirtualAddress + (entries[i] & 0xFFF);
				const auto place = reinterpret_cast<std::uintptr_t>(base) + rva;
				const auto value = stock_value(nt, rva);
				if (read32(place) != static_cast<std::uint32_t>(game::game_offset(value))) continue;
				if (std::any_of(std::begin(foreign_ends), std::end(foreign_ends), [&](const std::uint32_t site)
					{ return place - game::game_offset(site) < 8; })) continue;
				for (std::size_t r = 0; r < ranges.size(); ++r)
				{
					const auto begin = ranges[r].begin;
					if (value - begin >= ranges[r].size) continue;
					utils::hook::set<std::uint32_t>(place, reinterpret_cast<std::uint32_t>(ranges[r].target) + value - begin);
					++counts[r];
					break;
				}
			}
			at += block->SizeOfBlock;
		}
		std::string().swap(stock_module);
		for (std::size_t r = 0; r < ranges.size(); ++r)
			console::info("player_limit: %08X moved, %u references\n", ranges[r].begin, counts[r]);
	}

	// Replaces SV_InitClients' allocator 0x102F5B50, which takes twelve slots from a fixed pool.
	static void* allocate_clients()
	{
		std::memset(new_clients, 0, limit * client_size);
		*reinterpret_cast<std::uint8_t**>(game::game_offset(0x11CA5D8C)) = new_clients;
		return new_clients;
	}

	// The two places that clear cg_t (0x887D0 bytes at cgArray) must clear what moved out of it as well.
	static void* __cdecl clear_cgame(void* destination, const int value, const std::size_t size)
	{
		std::memset(new_cgame_bgs, 0, cgame_bgs_bytes);
		std::memset(new_snapshots, 0, 2 * new_snapshot_size);
		std::memset(new_cg_arrays, 0, cg_arrays_bytes);
		return std::memset(destination, value, size);
	}

	// GScr_SendXboxLiveRanks clears its two arrays with 12 * 4 bytes.
	static void* __cdecl clear_ranks(void* destination, const int value, std::size_t)
	{
		return std::memset(destination, value, limit * 4);
	}

	// SV_Shutdown clears the static server data, which the player ids were part of.
	static std::uint8_t* new_xuids{};
	static void* __cdecl clear_server(void* destination, const int value, const std::size_t size)
	{
		std::memset(new_xuids, 0, limit * 8);
		return std::memset(destination, value, size);
	}

	// Lag compensation. A shot moves the players back in time and afterwards puts them where they were;
	// positions and flags for twelve players are in the stack of the shooting function 0x10158880.
	// The stack keeps only the address of the real store: shots can nest, and an error can skip the end of one.
	constexpr std::uint32_t rewind_flags_offset = limit * 12;
	constexpr std::uint32_t rewind_store_size = rewind_flags_offset + limit;
	alignas(4) static std::uint8_t rewind_stores[8][(rewind_store_size + 3) & ~3u]{};
	static std::uint32_t next_rewind_store{};

	static void __cdecl rewind_players(const int time, void** stack)
	{
		auto* const store = rewind_stores[next_rewind_store++ % std::size(rewind_stores)];
		std::memset(store, 0, sizeof(rewind_stores[0])); // the original leaves early when lag compensation is off
		*stack = store;
		reinterpret_cast<void(__cdecl*)(int, void*)>(game::game_offset(0x10157CC0))(time, store);
	}

	static void __cdecl restore_players(void** stack)
	{
		reinterpret_cast<void(__cdecl*)(void*)>(game::game_offset(0x10157A00))(*stack);
	}

	// Vertices of animated models go to a buffer that is filled once per frame. Sixty bodies overflow the stock size.
	constexpr std::uint32_t stock_skin_buffer = 0x9C4000, skin_buffer = 2 * stock_skin_buffer;
	constexpr std::uint32_t skin_buffer_sizes[]{ 0x103AD712, 0x103AD72C, 0x103AD78C };

	// Replaces 0x10370070, which reserves room in that buffer. The original counts a skinning job before it
	// knows whether there is room. Without room no job follows, and the renderer waited for it forever.
	// The caller has another place for the vertices when this returns -1.
	static int __cdecl reserve_skinned_vertices(const int count, std::int32_t* bytes)
	{
		if (!read32(game::game_offset(0x110572BC))) return -1;
		const auto size = 40 * ((count + 1) & ~1);
		*bytes = size;
		auto* const jobs = reinterpret_cast<volatile long*>(game::game_offset(0x11A76358));
		auto* const used = *reinterpret_cast<volatile long**>(read32(game::game_offset(0x10C4873C)) + 0x90C90);
		InterlockedIncrement(jobs);
		const auto offset = InterlockedExchangeAdd(used, size);
		if (static_cast<std::uint32_t>(offset + size) <= skin_buffer) return offset;
		InterlockedDecrement(jobs);
		return -1;
	}

	// Bone matrices of all models drawn in a frame: 256 KiB per frame buffer. Sixty players overflow it, and a
	// player without bones is invisible for that frame. What does not fit goes to a second block.
	constexpr std::uint32_t skeleton_bytes = 0x3FFF0, extra_skeleton_bytes = 0x100000, skeleton_frame_stride = 0x1FA9E4;
	static std::uint8_t* extra_skeletons[2]{};

	// Replaces 0x10429580. The counter is the original one, which the game clears each frame.
	static std::uint32_t __cdecl allocate_skeleton(const std::uint32_t bytes)
	{
		const auto size = (bytes + 15) & ~15u;
		const auto frame = read32(game::game_offset(0x10AB92B4));
		const auto base = frame * skeleton_frame_stride;
		const auto offset = static_cast<std::uint32_t>(InterlockedExchangeAdd(
			reinterpret_cast<volatile long*>(game::game_offset(0x11A9FED8) + base), static_cast<long>(size)));
		if (offset + size <= skeleton_bytes) return read32(game::game_offset(0x11ADFEDC) + base) + offset;
		if (frame < std::size(extra_skeletons) && offset + size <= extra_skeleton_bytes)
			return reinterpret_cast<std::uint32_t>(extra_skeletons[frame]) + offset;
		return 0;
	}

	template <int first>
	static void __cdecl set_voice_string(const int index, const char* text)
	{
		if (index - first < static_cast<int>(stock_limit))
			utils::hook::invoke<void>(game::game_offset(0x102F6080), index, text);
	}

	// Makes a function return 0 for players from 12 on. Used where a table of twelve belongs to something
	// those players do not take part in: session (voice) slots and custom cameras.
	static utils::hook::detour guards[10];
	static void* guard_originals[10]{};
	static void guard(const std::size_t index, const std::uint32_t function, const std::function<void(utils::hook::assembler&)>& compare, const int cleanup)
	{
		auto* const stub = utils::hook::assemble([&](utils::hook::assembler& a)
		{
			const auto refuse = a.newLabel();
			compare(a);
			a.jge(refuse); // signed: -1 means every player
			a.jmp(dword_ptr(reinterpret_cast<std::uint32_t>(&guard_originals[index])));
			a.bind(refuse);
			a.xor_(eax, eax);
			if (cleanup) a.ret(cleanup);
			else a.ret();
		});
		guards[index].create(game::game_offset(function), stub);
		guard_originals[index] = guards[index].get_original();
	}

	static void install_guards()
	{
		const auto by_register = [](const asmjit::x86::Gp& player) { return [player](utils::hook::assembler& a) { a.cmp(player, stock_limit); }; };
		const auto by_argument = [](utils::hook::assembler& a) { a.cmp(dword_ptr(esp, 4), stock_limit); };
		guard(0, 0x101306D0, by_register(esi), 4);		// push camera
		guard(1, 0x101308D0, by_register(edx), 0);		// current camera
		guard(2, 0x10130710, by_register(eax), 0x10);	// pop camera
		guard(3, 0x10130920, by_argument, 0x2C);		// apply camera
		guard(4, 0x10130180, by_argument, 8);			// reset cameras
		guard(5, 0x102477B0, by_register(eax), 0);		// register a session user
		guard(6, 0x10248060, by_argument, 0);			// Session_UnregisterRemotePlayer
		guard(7, 0x102F8F40, by_register(edx), 0);		// team from the session user

		guard(8, 0x1030E830, by_register(esi), 0);		// scoreboard: muted
		guard(9, 0x103009C0, by_register(eax), 0);		// scoreboard: talking

		const auto at = [](const std::uint32_t address) { return reinterpret_cast<void*>(game::game_offset(address)); };
		utils::hook::jump(game::game_offset(0x102A7DE4), utils::hook::assemble([&](utils::hook::assembler& a) // selected score row
		{
			const auto session_user = a.newLabel();
			a.mov(eax, dword_ptr(edi));
			a.cmp(eax, stock_limit);
			a.jl(session_user);
			a.xor_(ecx, ecx);
			a.xor_(eax, eax);
			a.jmp(at(0x102A7E16));
			a.bind(session_user);
			a.lea(eax, dword_ptr(eax, eax, 2));
			a.jmp(at(0x102A7DE9));
		}));
		utils::hook::jump(game::game_offset(0x1028B4F1), utils::hook::assemble([&](utils::hook::assembler& a) // ranks command
		{
			const auto session_user = a.newLabel();
			a.cmp(esi, stock_limit);
			a.jl(session_user);
			a.add(esp, 4);
			a.jmp(at(0x1028B543));
			a.bind(session_user);
			a.lea(ecx, dword_ptr(esi, esi, 2));
			a.add(ecx, ecx);
			a.jmp(at(0x1028B4F6));
		}));
		utils::hook::jump(game::game_offset(0x1030C735), utils::hook::assemble([&](utils::hook::assembler& a) // CL_DeltaClient: voice
		{
			const auto session_user = a.newLabel();
			a.cmp(ebp, stock_limit);
			a.jl(session_user);
			a.jmp(at(0x1030C8AE));
			a.bind(session_user);
			a.mov(eax, dword_ptr(static_cast<std::uint32_t>(game::game_offset(0x11260B9C))));
			a.jmp(at(0x1030C73A));
		}));

		// GScr_SetPlayerTeamRank: skip the session user part
		auto* const rank = utils::hook::assemble([](utils::hook::assembler& a)
		{
			const auto skip = a.newLabel();
			a.cmp(eax, stock_limit);
			a.jge(skip);
			a.imul(eax, eax, 40);
			a.jmp(reinterpret_cast<void*>(game::game_offset(0x10199B08)));
			a.bind(skip);
			a.jmp(reinterpret_cast<void*>(game::game_offset(0x10199B1C)));
		});
		utils::hook::jump(game::game_offset(0x10199AFF), rank);
	}

	// The compiler unrolled these two loops over the players by six, and 63 is not a multiple of six.
	static void replace_unrolled_loops()
	{
		const auto at = [](const std::uint32_t address) { return reinterpret_cast<void*>(game::game_offset(address)); };

		// G_FreeEntity: players forget the entity. esi entity, edi its number, ebx 0, ebp 3FFh
		utils::hook::jump(game::game_offset(0x1018D5CA), utils::hook::assemble([&](utils::hook::assembler& a)
		{
			const auto loop = a.newLabel(), entity = a.newLabel(), target = a.newLabel(), next = a.newLabel();
			const auto first = static_cast<std::uint32_t>(game::game_offset(0x11961F80 + 0x184)); // g_entities[0].client
			a.mov(ecx, first);
			a.bind(loop);
			a.cmp(byte_ptr(ecx, -0x5C), bl); // in use
			a.je(next);
			a.mov(eax, dword_ptr(ecx));
			a.cmp(dword_ptr(eax, 0x3420), esi);
			a.jne(entity);
			a.mov(dword_ptr(eax, 0x3420), ebx);
			a.bind(entity);
			a.cmp(dword_ptr(eax, 0x3424), edi);
			a.jne(target);
			a.mov(dword_ptr(eax, 0x3424), ebp);
			a.bind(target);
			a.cmp(dword_ptr(eax, 0xF28), edi);
			a.jne(next);
			a.mov(dword_ptr(eax, 0xF28), ebp);
			a.bind(next);
			a.add(ecx, 0x290);
			a.cmp(ecx, dword_ptr(reinterpret_cast<std::uint32_t>(&player_entities_end)));
			a.jb(loop);
			a.jmp(at(0x1018D72B));
		}));

		// GScr_SendXboxLiveRanks: number of players in the message. eax level.clients, esi 2, ecx 0
		utils::hook::jump(game::game_offset(0x10197A54), utils::hook::assemble([&](utils::hook::assembler& a)
		{
			const auto loop = a.newLabel(), next = a.newLabel();
			a.add(eax, 0x3240); // connection state
			a.mov(edx, limit);
			a.bind(loop);
			a.cmp(dword_ptr(eax), esi);
			a.jne(next);
			a.add(ecx, 1);
			a.bind(next);
			a.add(eax, gclient_size);
			a.sub(edx, 1);
			a.jnz(loop);
			a.jmp(at(0x10197AA8));
		}));
	}

	static bool stock_bytes();

	static void reserve_blocks()
	{
		load_stock_module();
		new_cgame_bgs = reserve(cgame_bgs_bytes);
		new_clients = reserve(limit * client_size);
		new_server_bgs = reserve(client_info_offset + limit * client_info_size);
		new_snapshots = reserve(2 * new_snapshot_size);
		new_gclients = reserve(limit * gclient_size);
		new_snapshot_clients = reserve(32 * limit * limit * client_state_size);
		new_small_arrays = reserve(0x1000);
		new_archive = reserve((archive_count << archive_shift) * archive_entry);
		new_sent_entities = reserve(sent_entity_count * sent_entity_factor * sent_entity_size);
		new_player_tables = reserve(0x4000);
		new_client_arrays = reserve(0x2000);
		new_cg_arrays = reserve(cg_arrays_bytes);
		new_server_corpses = reserve(corpse_count * server_corpse_size);
		new_client_corpses = reserve(corpse_count * client_info_size);
		for (auto& block : extra_skeletons) block = reserve(extra_skeleton_bytes);
	}

	// Decides once whether the arrays can move, and reserves the blocks: other components ask for one of them.
	static bool usable()
	{
		static const bool result = []
		{
			if (!stock_bytes()) return false;
			try
			{
				reserve_blocks();
			}
			catch (const std::exception& error)
			{
				console::error("%s, sv_maxclients stays at 12\n", error.what());
				return false;
			}
			return true;
		}();
		return result;
	}

	static bool stock_bytes()
	{
		const auto byte_is = [](const std::uint32_t address, const std::uint8_t value)
		{
			if (*reinterpret_cast<const std::uint8_t*>(game::game_offset(address)) == value) return true;
			console::error("player_limit: %08X is not stock, 63 players unavailable\n", address);
			return false;
		};
		for (const auto address : player_number_bounds) if (!byte_is(address, stock_limit)) return false;
		for (const auto address : max_clients_maximum) if (!byte_is(address, stock_limit)) return false;
		for (const auto address : client_num_bits) if (!byte_is(address, 5)) return false;
		for (const auto address : delta_client_bits) if (!byte_is(address, 4)) return false;
		for (const auto address : first_corpse) if (!byte_is(address, stock_limit)) return false;
		for (const auto address : archive_sar) if (!byte_is(address, 5)) return false;
		if (!byte_is(corpse_queue_length, stock_corpse_count)) return false;
		for (const auto address : server_corpse_ends) if (!server_corpse_end(address)) return byte_is(address, 0);
		for (const auto address : client_corpse_ends)
			if (!operand_at(address, static_cast<std::uint32_t>(game::game_offset(client_corpses + client_corpse_tree + stock_corpse_count * client_info_size)))) return byte_is(address, 0);
		for (const auto address : archive_shl) if (!byte_is(address, 4)) return false;
		for (const auto address : { 0x10413D25u, 0x10413D83u, 0x10447259u }) if (!byte_is(address, stock_limit)) return false;
		for (const auto address : { 0x10197B9Eu, 0x10197BACu, 0x102F68D5u, 0x102F6C66u, 0x102F6C6Du, 0x102F800Eu, 0x1030D84Fu, 0x10309732u, 0x1028BDF8u }) if (!byte_is(address, 0xE8)) return false;
		for (const auto& calls : voice_string_calls) for (const auto address : calls) if (!byte_is(address, 0xE8)) return false;
		if (!byte_is(minus_first_corpse, 0xF4) || !byte_is(0x1018DD7D, 18) || !byte_is(0x10199AFF, 0x8D)
			|| !byte_is(0x1018D5CA, 0xB9) || !byte_is(0x10197A54, 0x05)) return false;
		const auto dword_is = [&](const std::uint32_t address, const std::uint32_t value)
		{
			return read32(game::game_offset(address)) == value || byte_is(address, static_cast<std::uint8_t>(~*reinterpret_cast<const std::uint8_t*>(game::game_offset(address))));
		};
		for (const auto address : session_max_clients)
			if (!dword_is(address, static_cast<std::uint32_t>(game::game_offset(0x113F60D0)))) return false;
		if (!dword_is(max_clients_flags, stock_max_clients_flags)) return false;
		for (const auto address : archive_divisors) if (!dword_is(address, archive_count)) return false;
		for (const auto address : archive_ages) if (!dword_is(address, 0u - archive_count)) return false;
		for (const auto address : sent_entity_counts) if (!dword_is(address, sent_entity_count)) return false;
		if (!dword_is(0x10197B74, stock_limit * gclient_size) || !dword_is(0x1045A378, stock_limit * client_size)) return false;
		for (const auto address : snapshot_client_refs)
			if (std::none_of(std::begin(snapshot_client_fields), std::end(snapshot_client_fields), [&](const std::uint32_t field)
				{ return operand_at(address, snapshot_clients_offset + field) != 0; })) return byte_is(address, 0);
		for (const auto address : clears_of_40) if (!dword_is(address, stock_limit * 40)) return false;
		for (const auto address : clears_of_12) if (!dword_is(address, stock_limit * 12)) return false;
		if (!dword_is(0x10282552, stock_limit) || !dword_is(0x1028B881, stock_limit) || !byte_is(0x104204EC, stock_limit)
			|| !byte_is(0x10421E72, stock_limit - 1) || !byte_is(0x102B87A8, stock_limit - 1)
			|| !byte_is(0x102A7DE4, 0x8B) || !byte_is(0x1028B4F1, 0x8D) || !byte_is(0x1030C735, 0xA1)) return false;
		for (const auto address : { 0x102B10EFu, 0x102B115Du, 0x102B1222u }) if (!dword_is(address, 0x15828)) return false;
		for (const auto address : { 0x102B10B9u, 0x102B11E7u }) if (!dword_is(address, 0x560A8)) return false;
		for (const auto address : { 0x102B1267u, 0x102B12EEu }) if (!dword_is(address, 0x561C0)) return false;
		if (!dword_is(0x102B12FD, 0x72B8) || !dword_is(0x102B12A6, 0x1584C) || !dword_is(0x102B1113, 0x72C4)
			|| !dword_is(0x1028A8DF, 0x5873C) || !dword_is(0x1028A999, 0x58764)) return false;
		if (!dword_is(0x10157CDB, 0x9C) || !dword_is(0x10157DA3, stock_limit * 12) || !dword_is(0x10157A31, stock_limit * 12)
			|| !byte_is(0x101588BF, 0xE8) || !byte_is(0x10158F8D, 0xE8)) return false;
		for (const auto address : skin_buffer_sizes) if (!dword_is(address, stock_skin_buffer)) return false;
		if (!byte_is(0x10370070, 0x83)) return false;
		if (!byte_is(0x10429580, 0x56) || !dword_is(0x104295A8, 0x3FFF0) || !dword_is(0x10429596, 0x11A9FED8 - 0x10000000 + static_cast<std::uint32_t>(game::game_offset(0x10000000)))) return false;
		return byte_is(0x102F3A58, 0xC6) && byte_is(0x102F3A93, 0x80) && byte_is(0x101ACEE2, 0x12);
	}

	static game::dvar_s* max_clients()
	{
		return *reinterpret_cast<game::dvar_s**>(game::game_offset(0x112EBEFC));
	}

	// SV_SpawnServer: the previous match is gone and the next one has not started. The original registers
	// sv_maxclients, which makes a latched value current.
	static void bound_max_clients()
	{
		utils::hook::invoke<void>(game::game_offset(0x102F5EB0));
		set_format(max_clients()->current.integer > static_cast<int>(stock_limit));
	}

	// Replaces SV_ChangeMaxClients 0x102F5D00, used when a server is already running. The original copies all
	// connected clients to temporary memory and back, up to 41 MiB, to resize a block that has one size here.
	static void change_max_clients()
	{
		auto* const dvar = max_clients();
		const auto previous = dvar->current.integer;
		const auto state = [](const std::uint32_t slot) -> int& { return *reinterpret_cast<int*>(new_clients + slot * client_size); };
		for (std::uint32_t slot = 0; slot < limit; ++slot)
			if (state(slot) >= 2) dvar->latched.integer = std::max(dvar->latched.integer, static_cast<int>(slot) + 1);
		bound_max_clients();
		if (dvar->current.integer == previous) return;
		for (std::uint32_t slot = 0; slot < limit; ++slot)
			if (state(slot) < 2) std::memset(new_clients + slot * client_size, 0, client_size);
	}

	// SV_MapRestart loads the map again if sv_maxclients was modified; a latched value does not count for it.
	static void sync_threads_for_restart()
	{
		utils::hook::invoke<void>(game::game_offset(0x103F6F60));
		auto* const dvar = max_clients();
		if (dvar && dvar->latched.integer != dvar->current.integer) dvar->modified = true;
	}

	// xpartygo sets sv_maxclients to party_maxplayers, 12 at most. A private match keeps a larger value: only the
	// host can have chosen it. Other lobbies stay at the lobby's size, so that everyone in them can play.
	static int __cdecl lobby_max_clients(const int party_maximum)
	{
		const auto* const dvar = max_clients();
		const auto* const private_match = game::Dvar_FindVar("xblive_privatematch");
		const auto is_private = private_match && static_cast<unsigned char>(private_match->type) == game::DVAR_TYPE_BOOL && private_match->current.enabled;
		return is_private && dvar->latched.integer > static_cast<int>(stock_limit) ? dvar->latched.integer : party_maximum;
	}

	// The online session has twelve members. With a larger size the client would remove all of them and resize it.
	static int session_size{};
	static int __cdecl parse_max_clients(const char* text)
	{
		const auto value = std::atoi(text);
		session_size = std::min(value, static_cast<int>(stock_limit));
		return value;
	}

	// CL_ParseGamestate: the config strings are complete, entities follow. The first string is the server info.
	static int __cdecl scan_north(const char* text, const char* format, float* x, float* y, float* z)
	{
		const auto* const running = *reinterpret_cast<game::dvar_s**>(game::game_offset(0x10711ABC));
		if (!running || !running->current.enabled) // a local server has already chosen
		{
			constexpr std::string_view key = "\\sv_maxclients\\";
			const auto* const info = reinterpret_cast<const char*>(game::game_offset(0x11A7FDFC)) + read32(game::game_offset(0x11A7DDFC));
			const auto* const found = std::strstr(info, key.data());
			set_format(found && std::atoi(found + key.size()) > static_cast<int>(stock_limit));
		}
		return reinterpret_cast<int(__cdecl*)(const char*, const char*, ...)>(game::game_offset(0x1013308D))(text, format, x, y, z);
	}

	static void patch()
	{
		new_xuids = new_small_arrays;
		auto* const new_scores = new_cg_arrays;
		auto* const new_positions = new_cg_arrays + 0x1000;
		auto* const new_velocities = new_cg_arrays + 0x1800;
		auto* const new_times = new_cg_arrays + 0x2000;

		const auto array_end = client_info_offset + stock_limit * client_info_size;
		const auto cgame_info = static_cast<std::uint32_t>(game::game_offset(cgame + 0x8002C));
		const auto cgame_shift = reinterpret_cast<std::uint32_t>(new_cgame_bgs) + client_info_offset - cgame_info;

		// Loop ends first: they point just behind the arrays and would otherwise look like other variables.
		const auto move_end = [&](const std::uint32_t site, const std::uint32_t old_bgs, std::uint8_t* target)
		{
			const auto old_end = static_cast<std::uint32_t>(game::game_offset(old_bgs + array_end));
			for (std::uint32_t i = 1; i <= 6; ++i)
			{
				const auto place = game::game_offset(site) + i;
				const auto field = read32(place) - old_end;
				if (field >= client_info_size) continue;
				const auto info = reinterpret_cast<std::uint32_t>(target) + client_info_offset + field;
				add_count_site(place, 4, info + stock_limit * client_info_size, info + limit * client_info_size);
				return;
			}
			throw std::runtime_error("player_limit: loop end not found");
		};
		for (const auto site : server_loop_ends) move_end(site, server_bgs, new_server_bgs);
		for (const auto site : cgame_loop_ends) move_end(site, cgame_bgs, new_cgame_bgs);

		move_ranges({
			{ server_bgs, array_end, new_server_bgs },
			{ cgame_bgs, array_end, new_cgame_bgs },
			{ 0x12AFED90, stock_limit * gclient_size, new_gclients },
			{ 0x125625A0, 0xC6000, new_snapshot_clients },		// svs snapshot clients; count 0x11CA5D94 is 32*n*n
			{ 0x129FE6A0, stock_limit * 8, new_small_arrays },			// xuids
			{ 0x11A34678, stock_limit * 4, new_small_arrays + 0x400 },	// level.sortedClients
			{ 0x11A3BC24, stock_limit * 4, new_small_arrays + 0x600 },	// ranks sent by GScr_SendXboxLiveRanks
			{ 0x11A3BBF4, stock_limit * 4, new_small_arrays + 0x800 },
			{ server_corpses, stock_corpse_count * server_corpse_size, new_server_corpses },
			{ client_corpses, stock_corpse_count * client_info_size, new_client_corpses },
			{ compass_actors, stock_limit * 40, new_client_arrays },
			{ name_fades, stock_limit * 12, new_client_arrays + 0x1000 },
			{ scores, stock_limit * 40, new_scores },
			{ velocities, stock_limit * 12, new_velocities },
			{ archive, archive_count * archive_entry, new_archive },
			{ sent_entities, sent_entity_count * sent_entity_size, new_sent_entities },
			{ 0x1134BFB0, stock_limit * 0x44, new_player_tables },			// message sizes, by client
			{ 0x113D1354, 24 * 32, new_player_tables + 0x2000 },			// UI_BuildPlayerList: names
			{ 0x113D1654, stock_limit * 4, new_player_tables + 0x3000 },	// and numbers
		});

		const auto set8 = [](const std::uint32_t address, const std::uint32_t value) { utils::hook::set<std::uint8_t>(game::game_offset(address), static_cast<std::uint8_t>(value)); };
		const auto set32 = [](const std::uint32_t address, const std::uint32_t value) { utils::hook::set<std::uint32_t>(game::game_offset(address), value); };
		// These keep their stock value for up to 12 players
		const auto count8 = [](const std::uint32_t address, const std::uint32_t large)
		{
			const auto place = game::game_offset(address);
			add_count_site(place, 1, *reinterpret_cast<const std::uint8_t*>(place), static_cast<std::uint8_t>(large));
		};
		const auto count32 = [](const std::uint32_t address, const std::uint32_t large)
		{
			const auto place = game::game_offset(address);
			add_count_site(place, 4, read32(place), large);
		};
		for (const auto address : archive_divisors) set32(address, archive_count << archive_shift);
		for (const auto address : archive_ages) set32(address, 0u - (archive_count << archive_shift));
		for (const auto address : archive_sar) set8(address, 5 + archive_shift);
		for (const auto address : archive_shl) set8(address, 4 + archive_shift);
		for (const auto address : sent_entity_counts) set32(address, sent_entity_count * sent_entity_factor);

		for (const auto address : first_corpse) count8(address, limit);
		count8(minus_first_corpse, 0u - limit);
		const auto corpse_shift = reinterpret_cast<std::uint32_t>(new_client_corpses) - static_cast<std::uint32_t>(game::game_offset(client_corpses));
		for (const auto address : corpse_info_minus_players)
		{
			const auto place = game::game_offset(address);
			const auto moved = read32(place) + corpse_shift;
			add_count_site(place, 4, moved, moved - (limit - stock_limit) * client_info_size);
		}
		count32(corpse_queue_length, corpse_count);
		for (const auto address : server_corpse_ends)
		{
			const auto end = server_corpse_end(address);
			const auto first = reinterpret_cast<std::uint32_t>(new_server_corpses) + end.field;
			add_count_site(game::game_offset(address) + end.operand, 4, first + stock_corpse_count * server_corpse_size, first + corpse_count * server_corpse_size);
		}
		for (const auto address : client_corpse_ends)
		{
			const auto first = reinterpret_cast<std::uint32_t>(new_client_corpses) + client_corpse_tree;
			add_count_site(game::game_offset(address) + 2, 4, first + stock_corpse_count * client_info_size, first + corpse_count * client_info_size);
		}
		count8(0x1018DD7D, limit + corpse_count);	// G_FreeEntity: players and corpses do not go to the free list

		count32(0x10413D25, limit);	// compass target: next player, modulo and count
		count8(0x10413D83, limit);
		count8(0x10447259, limit);	// ClientScr_SetSessionTeam
		count32(0x10197B74, limit * gclient_size);	// GScr_SendXboxLiveRanks
		count32(0x1045A378, limit * client_size);		// Script_KickPlayer
		for (const auto address : { 0x10197B9Eu, 0x10197BACu }) utils::hook::call(game::game_offset(address), clear_ranks);
		utils::hook::call(game::game_offset(0x102F68D5), clear_server);
		for (const auto address : voice_string_calls[0]) utils::hook::call(game::game_offset(address), set_voice_string<0x155>);
		for (const auto address : voice_string_calls[1]) utils::hook::call(game::game_offset(address), set_voice_string<0x161>);
		for (const auto address : voice_string_calls[2]) utils::hook::call(game::game_offset(address), set_voice_string<0x16D>);
		install_guards();

		for (const auto address : clears_of_40) set32(address, limit * 40);
		for (const auto address : clears_of_12) set32(address, limit * 12);
		count32(0x102824DA, static_cast<std::uint32_t>(game::game_offset(0x113FFEC0 + limit * 0x230 + 0x184)));	// compass: entities of players
		count32(0x10282552, limit);
		count32(0x1028B881, limit);		// score rows
		count8(0x104204EC, limit);		// trace hit a player
		count8(0x10421E72, limit - 1);	// obituary
		count8(0x102B87A8, limit - 1);	// animation event

		// 0x102B1070 and the scoreboard compute addresses from cgArray, some in elements: cgArray + (n + k) * 12.
		// k * 12 has to equal the distance modulo 2^32, so k = distance / 4 divided by three modulo 2^30.
		const auto from_cgame = [](const std::uint8_t* target) { return reinterpret_cast<std::uint32_t>(target) - static_cast<std::uint32_t>(game::game_offset(cgame)); };
		const auto in_twelves = [&](const std::uint8_t* target) { return from_cgame(target) / 4 * 0xAAAAAAABu & 0x3FFFFFFFu; };
		if (from_cgame(new_positions) % 4) throw std::runtime_error("player_limit: misaligned block");
		for (const auto address : { 0x102B10EFu, 0x102B115Du, 0x102B1222u }) set32(address, from_cgame(new_positions) / 4);
		for (const auto address : { 0x102B10B9u, 0x102B11E7u }) set32(address, from_cgame(new_positions) + 8);
		set32(0x102B12FD, in_twelves(new_positions));
		set32(0x102B12A6, from_cgame(new_velocities) / 4);
		set32(0x102B1113, in_twelves(new_velocities));
		for (const auto address : { 0x102B1267u, 0x102B12EEu }) set32(address, from_cgame(new_times));
		set32(0x1028A8DF, from_cgame(new_scores) - 0x18);
		set32(0x1028A999, from_cgame(new_scores) + 0x10);

		for (const auto site : cgame_relative_info)
		{
			bool found = false;
			for (std::uint32_t i = 1; i <= 7 && !found; ++i)
			{
				const auto place = game::game_offset(site) + i;
				const auto value = read32(place);
				if (value - (cgame_bgs - cgame) >= client_info_offset + client_info_size) continue;
				utils::hook::set<std::uint32_t>(place, value + cgame_shift);
				found = true;
			}
			if (!found) throw std::runtime_error("player_limit: cgame offset not found");
		}

		// cgame snapshots: clients[] moves behind the struct, everything else keeps its offset
		for (const auto site : snapshot_client_refs)
		{
			const auto field = snapshot_field(site);
			utils::hook::set<std::uint32_t>(game::game_offset(site) + operand_at(site, snapshot_clients_offset + field), snapshot_size + field);
		}
		const auto old_snapshots = static_cast<std::uint32_t>(game::game_offset(0x129FE8E8));
		for (const auto site : { 0x1044A352u, 0x1044A36Du })
		{
			const auto at = operand_at(site, old_snapshots);
			if (!at) throw std::runtime_error("player_limit: snapshot base not found");
			utils::hook::set<std::uint8_t*>(game::game_offset(site) + at, new_snapshots);
		}
		utils::hook::set<std::uint32_t>(game::game_offset(0x1044A367) + operand_at(0x1044A367, snapshot_size), new_snapshot_size);
		count32(0x10302CA0, limit);

		for (const auto address : player_number_bounds) count8(address, limit);
		for (const auto address : max_clients_maximum) set8(address, limit);
		set32(max_clients_flags, stock_max_clients_flags | game::dvar_flags::latched); // a running match keeps its value
		for (const auto address : client_num_bits) count8(address, 6);
		for (const auto address : delta_client_bits) count8(address, 6);

		// G_InitGame: first free entity (12 players + 6) and the size cleared at level.clients
		count32(0x101ACEE2, limit + corpse_count);
		bool cleared = false;
		for (auto address = 0x101ACE80u; address < 0x101ACE96u && !cleared; ++address)
			if (read32(game::game_offset(address)) == stock_limit * gclient_size)
			{
				utils::hook::set<std::uint32_t>(game::game_offset(address), limit * gclient_size);
				cleared = true;
			}
		if (!cleared) throw std::runtime_error("player_limit: level.clients size not found");
		replace_unrolled_loops();

		set32(0x10157CDB, rewind_store_size);
		set32(0x10157DA3, rewind_flags_offset);
		set32(0x10157A31, rewind_flags_offset);
		for (const auto address : skin_buffer_sizes) set32(address, skin_buffer);
		utils::hook::jump(game::game_offset(0x10370070), reserve_skinned_vertices);
		utils::hook::jump(game::game_offset(0x10429580), utils::hook::assemble([](utils::hook::assembler& a)
		{
			a.push(eax); // size
			a.call(reinterpret_cast<void*>(allocate_skeleton));
			a.add(esp, 4);
			a.ret();
		}));
		utils::hook::call(game::game_offset(0x101588BF), rewind_players);
		utils::hook::call(game::game_offset(0x10158F8D), restore_players);

		utils::hook::jump(game::game_offset(0x102F5B50), allocate_clients);
		for (const auto start : { 0x102C1986u, 0x102C21DEu })
		{
			const auto call = game::game_offset(start) + 5;
			if (*reinterpret_cast<const std::uint8_t*>(call) != 0xE8) throw std::runtime_error("player_limit: cgame clear not found");
			utils::hook::call(call, clear_cgame);
		}

		// SV_SendClientMessages 0x102F39A0 marks clients in twelve bytes of its stack. Both instructions are
		// five bytes, so each becomes a call; mov and ret leave the flags the code around them relies on.
		auto* const code = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
		if (!code) throw std::runtime_error("player_limit: no memory for code");
		const std::uint8_t mark[]{ 0xC6, 0x87, 0, 0, 0, 0, 1, 0xC3 };	// mov byte ptr [edi+flags], 1 / ret
		const std::uint8_t test[]{ 0x80, 0xBF, 0, 0, 0, 0, 0, 0xC3 };	// cmp byte ptr [edi+flags], 0 / ret
		std::memcpy(code, mark, sizeof(mark));
		std::memcpy(code + 16, test, sizeof(test));
		*reinterpret_cast<std::uint8_t**>(code + 2) = send_flags;
		*reinterpret_cast<std::uint8_t**>(code + 18) = send_flags;
		utils::hook::call(game::game_offset(0x102F3A58), code);
		utils::hook::call(game::game_offset(0x102F3A93), code + 16);

		utils::hook::call(game::game_offset(0x102F6C66), bound_max_clients);
		utils::hook::call(game::game_offset(0x102F6C6D), change_max_clients);
		utils::hook::call(game::game_offset(0x102F800E), sync_threads_for_restart);
		utils::hook::call(game::game_offset(0x1030D84F), scan_north);
		for (const auto address : session_max_clients) set32(address, reinterpret_cast<std::uint32_t>(&session_size));
		utils::hook::call(game::game_offset(0x1028BDF8), parse_max_clients);
		utils::hook::call(game::game_offset(0x10309732), utils::hook::assemble([](utils::hook::assembler& a) // ecx: value
		{
			a.push(ecx);
			a.call(reinterpret_cast<void*>(lobby_max_clients));
			a.add(esp, 4);
			a.mov(ecx, eax);
			a.jmp(reinterpret_cast<void*>(game::game_offset(0x102780F0)));
		}));
		set_format(false);
	}

	// The stack bytes were cleared on entry; the flags need the same.
	utils::hook::detour send_messages_hook;
	void send_messages_stub()
	{
		std::memset(send_flags, 0, sizeof(send_flags));
		send_messages_hook.invoke<void>();
	}

	int max_players() { return static_cast<int>(large_format ? limit : stock_limit); }
	int capacity() { return static_cast<int>(available ? limit : stock_limit); }

	std::uintptr_t cgame_client_info()
	{
		return usable() ? reinterpret_cast<std::uintptr_t>(new_cgame_bgs) + client_info_offset : game::game_offset(cgame_bgs + client_info_offset);
	}

	class component final : public component_interface
	{
	public:
		void post_load() override
		{
			if (!usable()) return;
			patch();
			send_messages_hook.create(game::game_offset(0x102F39A0), send_messages_stub);
			available = true;
			console::info("player_limit: sv_maxclients up to %u\n", limit);
		}
	};
}

REGISTER_COMPONENT(player_limit::component)
