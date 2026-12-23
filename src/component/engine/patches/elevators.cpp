#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "component/engine/console/console.hpp"
#include "component/utils/scheduler.hpp"
#include "game/game.hpp"

#include <utils/hook.hpp>

namespace elevators
{
	enum setting : int
	{
		setting_off,
		setting_normal,
		setting_easy,
		setting_count,
	};

	struct trace_t
	{
		float fraction;
		std::uint8_t unused[0x24];
		bool allsolid;
		bool startsolid;
		bool walkable;
	};
	static_assert(offsetof(trace_t, allsolid) == 0x28);
	static_assert(offsetof(trace_t, startsolid) == 0x29);
	static_assert(sizeof(trace_t) == 0x2C);
	static_assert(offsetof(game::dvar_s, current) == 0x10);

	struct pmove_offsets
	{
		static constexpr std::size_t player_state = 0x0;
		static constexpr std::size_t trace_mask = 0x5C;
		static constexpr std::size_t mins = 0xE4;
		static constexpr std::size_t maxs = 0xF0;
	};

	struct player_state_offsets
	{
		static constexpr std::size_t movement_flags = 0xC;
		static constexpr std::size_t origin = 0x20;
		static constexpr std::size_t ground_entity = 0x80;
		static constexpr std::size_t jump_origin = 0x8C;
		static constexpr std::size_t client_number = 0xE8;
	};

	struct movement_locals_offsets
	{
		static constexpr std::size_t walking = 0x2C;
		static constexpr std::size_t ground_plane = 0x30;
		static constexpr std::size_t almost_ground_plane = 0x34;
		static constexpr std::size_t ground_trace = 0x38;
	};

	struct duck_trace_site
	{
		std::uintptr_t address;
		std::uint8_t call_register;
	};

	constexpr std::uintptr_t correct_all_solid_call = 0x101E4548;
	constexpr std::uintptr_t correct_all_solid_address = 0x101DCE20;
	constexpr std::uintptr_t player_trace_address = 0x101DCA30;
	constexpr std::uintptr_t nudge_table_address = 0x104B3020;
	constexpr int nudge_count = 26;
	constexpr int entity_none = 1023;
	constexpr int jumping_flag = 0x4000;
	constexpr float ground_probe_distance = 1.25f;

	constexpr std::uint8_t call_eax = 0xD0;
	constexpr std::uint8_t call_ecx = 0xD1;
	constexpr duck_trace_site duck_trace_sites[] =
	{
		{0x101E2A36, call_ecx},
		{0x101E2BB9, call_ecx},
		{0x101E2E30, call_eax},
		{0x101E2F68, call_eax},
		{0x101E3072, call_ecx},
	};

	static game::dvar_s* bg_elevators{};
	static const char* setting_names[] = { "off", "normal", "easy" };
	static_assert(std::size(setting_names) == setting_count);
	static std::uintptr_t native_correct_all_solid{};
	static std::uintptr_t native_player_trace{};

	template <typename T>
	static T& field(std::uint8_t* base, const std::size_t offset)
	{
		return *reinterpret_cast<T*>(base + offset);
	}

	static void player_trace(std::uint8_t* pm, trace_t* trace, const float* from, const float* to)
	{
		auto* const ps = field<std::uint8_t*>(pm, pmove_offsets::player_state);
		const auto* const mins = &field<float>(pm, pmove_offsets::mins);
		const auto* const maxs = &field<float>(pm, pmove_offsets::maxs);
		const int client = field<int>(ps, player_state_offsets::client_number);
		const int contents = field<int>(pm, pmove_offsets::trace_mask);
		__asm
		{
			push esi
			mov esi, pm
			push contents
			push client
			push to
			push maxs
			push mins
			push from
			push trace
			call dword ptr [native_player_trace]
			add esp, 1Ch
			pop esi
		}
	}

	static int __cdecl correct_all_solid(std::uint8_t* pm, std::uint8_t* pml, trace_t* trace)
	{
		auto* const ps = field<std::uint8_t*>(pm, pmove_offsets::player_state);
		auto* const origin = &field<float>(ps, player_state_offsets::origin);
		const auto* const nudges = reinterpret_cast<const float(*)[3]>(game::game_offset(nudge_table_address));
		const int current = bg_elevators->current.integer;

		for (int i = 0; i < nudge_count; ++i)
		{
			const float start[3] = { origin[0] + nudges[i][0], origin[1] + nudges[i][1], origin[2] + nudges[i][2] };
			player_trace(pm, trace, start, start);
			if (trace->startsolid && current != setting_easy) continue;

			const float end[3] = { start[0], start[1], start[2] - ground_probe_distance };
			player_trace(pm, trace, start, end);
			if (trace->startsolid && current == setting_off) continue;

			field<trace_t>(pml, movement_locals_offsets::ground_trace) = *trace;
			for (int axis = 0; axis < 3; ++axis)
				origin[axis] = start[axis] + (end[axis] - start[axis]) * trace->fraction;
			return 1;
		}

		field<int>(ps, player_state_offsets::ground_entity) = entity_none;
		field<int>(pml, movement_locals_offsets::walking) = 0;
		field<int>(pml, movement_locals_offsets::ground_plane) = 0;
		field<int>(pml, movement_locals_offsets::almost_ground_plane) = 0;
		field<int>(ps, player_state_offsets::movement_flags) &= ~jumping_flag;
		field<float>(ps, player_state_offsets::jump_origin) = 0.0f;
		return 0;
	}

	static __declspec(naked) void correct_all_solid_stub()
	{
		__asm
		{
			mov ecx, bg_elevators
			test ecx, ecx
			jz native
			cmp dword ptr [ecx + 10h], setting_normal
			je native
			push dword ptr [esp + 8]
			push dword ptr [esp + 8]
			push eax
			call correct_all_solid
			add esp, 0Ch
			ret
		native:
			jmp dword ptr [native_correct_all_solid]
		}
	}

	static __declspec(naked) void duck_trace_eax_stub()
	{
		__asm
		{
			push dword ptr [esp + 1Ch]
			push dword ptr [esp + 1Ch]
			push dword ptr [esp + 1Ch]
			push dword ptr [esp + 1Ch]
			push dword ptr [esp + 1Ch]
			push dword ptr [esp + 1Ch]
			push dword ptr [esp + 1Ch]
			call eax
			add esp, 1Ch
			mov ecx, bg_elevators
			test ecx, ecx
			jz done
			cmp dword ptr [ecx + 10h], setting_easy
			jne done
			mov eax, [esp + 4]
			mov byte ptr [eax + 28h], 0
		done:
			ret 1Ch
		}
	}

	static __declspec(naked) void duck_trace_ecx_stub()
	{
		__asm
		{
			mov eax, ecx
			jmp duck_trace_eax_stub
		}
	}

	static bool engine_code_matches()
	{
		const auto call = game::game_offset(correct_all_solid_call);
		if (*reinterpret_cast<const std::uint8_t*>(call) != 0xE8
			|| call + 5 + *reinterpret_cast<const std::int32_t*>(call + 1) != game::game_offset(correct_all_solid_address))
			return false;

		constexpr std::uint8_t trace_prefix[] = { 0x8B, 0x4C, 0x24, 0x18, 0x8B, 0x54, 0x24, 0x14, 0x0F, 0xB6, 0x86, 0x10, 0x01 };
		if (std::memcmp(reinterpret_cast<const void*>(game::game_offset(player_trace_address)), trace_prefix, sizeof(trace_prefix)))
			return false;

		for (const auto& site : duck_trace_sites)
		{
			const std::uint8_t expected[] = { 0xFF, site.call_register, 0x83, 0xC4, 0x1C, 0x80, 0x7C, 0x24, 0x5C, 0x00 };
			if (std::memcmp(reinterpret_cast<const void*>(game::game_offset(site.address)), expected, sizeof(expected)))
				return false;
		}
		return true;
	}

	class component final : public component_interface
	{
	public:
		void post_load() override
		{
			if (!engine_code_matches())
			{
				console::warn("[movement] bg_elevators skipped: unexpected engine instructions\n");
				return;
			}

			native_correct_all_solid = game::game_offset(correct_all_solid_address);
			native_player_trace = game::game_offset(player_trace_address);
			utils::hook::call(game::game_offset(correct_all_solid_call), correct_all_solid_stub);
			for (const auto& site : duck_trace_sites)
				utils::hook::call(game::game_offset(site.address),
					site.call_register == call_eax ? duck_trace_eax_stub : duck_trace_ecx_stub);

			scheduler::once([]
			{
				game::DvarLimits domain{};
				domain.enumeration.stringCount = setting_count;
				domain.enumeration.strings = setting_names;
				game::DvarValue value{};
				value.integer = setting_normal;
				bg_elevators = game::Dvar_RegisterVariant("bg_elevators", game::DVAR_TYPE_ENUM,
					game::dvar_flags::replicated, "Elevator glitch: off, normal (stock) or easy.",
					0, value, domain);
			}, scheduler::main);
		}
	};
}

REGISTER_COMPONENT(elevators::component)
