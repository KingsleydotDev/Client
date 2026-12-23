#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "component/engine/console/console.hpp"
#include "component/utils/scheduler.hpp"
#include "game/dvars.hpp"
#include "game/game.hpp"

#include <utils/hook.hpp>

namespace barrier_clips
{
	constexpr std::uintptr_t pmove_single_call = 0x101E6097;
	constexpr std::uintptr_t pmove_single_address = 0x101E54C0;
	constexpr std::uintptr_t ladder_trace_call = 0x101F3127;
	constexpr std::uintptr_t player_trace_address = 0x101DCA30;
	constexpr std::uintptr_t beam_handler_load = 0x101F14EF;
	constexpr std::uintptr_t trace_handlers_address = 0x10555BE0;
	constexpr std::uintptr_t prone_mask_pushes[] =
	{
		0x1020EF0F, 0x1020F0A7, 0x1020F262,
		0x1020F3DD, 0x1020F6FD, 0x1020F7A0,
		0x1020F8DD, 0x1020FC35, 0x1020FCE2,
	};

	constexpr std::size_t pmove_trace_mask = 0x5C;

	enum contents : int
	{
		contents_prop_clip = 0x200,
		contents_player_clip = 0x10000,
		prone_mask = 0x810011,
		prone_mask_props_only = (prone_mask & ~contents_player_clip) | contents_prop_clip,
	};

	static_assert(offsetof(game::dvar_s, current) == 0x10);

	static game::dvar_s* bg_disable_barrier_clips{};
	static std::uintptr_t native_pmove_single{};
	static std::uintptr_t native_player_trace{};
	static std::uintptr_t trace_handlers{};

	static int __cdecl pmove_single_stub(std::uint8_t* pm, int argument)
	{
		const auto native = reinterpret_cast<int(__cdecl*)(std::uint8_t*, int)>(native_pmove_single);
		if (!bg_disable_barrier_clips || !bg_disable_barrier_clips->current.enabled) return native(pm, argument);

		auto& mask = *reinterpret_cast<int*>(pm + pmove_trace_mask);
		if (!(mask & contents_player_clip)) return native(pm, argument);

		const int prop_clip = mask & contents_prop_clip;
		mask = (mask & ~contents_player_clip) | contents_prop_clip;
		const int result = native(pm, argument);
		mask = (mask & ~contents_prop_clip) | contents_player_clip | prop_clip;
		return result;
	}

	static __declspec(naked) void ladder_trace_stub()
	{
		__asm
		{
			mov eax, bg_disable_barrier_clips
			test eax, eax
			jz native
			cmp byte ptr [eax + 10h], 0
			je native
			or dword ptr [esp + 1Ch], contents_player_clip
		native:
			jmp dword ptr [native_player_trace]
		}
	}

	static __declspec(naked) void beam_handler_stub()
	{
		__asm
		{
			mov eax, trace_handlers
			mov eax, [eax + ecx * 8]
			mov edx, bg_disable_barrier_clips
			test edx, edx
			jz done
			cmp byte ptr [edx + 10h], 0
			je done
			or dword ptr [esp + 18h], contents_player_clip
		done:
			ret
		}
	}

	static __declspec(naked) void prone_mask_stub()
	{
		__asm
		{
			push dword ptr [esp]
			mov dword ptr [esp + 4], prone_mask
			pushfd
			push eax
			mov eax, bg_disable_barrier_clips
			test eax, eax
			jz done
			cmp byte ptr [eax + 10h], 0
			je done
			mov dword ptr [esp + 0Ch], prone_mask_props_only
		done:
			pop eax
			popfd
			ret
		}
	}

	static bool is_call_to(const std::uintptr_t site, const std::uintptr_t target)
	{
		const auto call = game::game_offset(site);
		return *reinterpret_cast<const std::uint8_t*>(call) == 0xE8
			&& call + 5 + *reinterpret_cast<const std::int32_t*>(call + 1) == game::game_offset(target);
	}

	static bool engine_code_matches()
	{
		if (!is_call_to(pmove_single_call, pmove_single_address)
			|| !is_call_to(ladder_trace_call, player_trace_address))
			return false;

		constexpr std::uint8_t handler_load[] = { 0x8B, 0x04, 0xCD };
		const auto load = game::game_offset(beam_handler_load);
		if (std::memcmp(reinterpret_cast<const void*>(load), handler_load, sizeof(handler_load))
			|| *reinterpret_cast<const std::uintptr_t*>(load + sizeof(handler_load)) != game::game_offset(trace_handlers_address))
			return false;

		for (const auto address : prone_mask_pushes)
		{
			const auto push = game::game_offset(address);
			if (*reinterpret_cast<const std::uint8_t*>(push) != 0x68
				|| *reinterpret_cast<const std::int32_t*>(push + 1) != prone_mask)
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
				console::warn("[movement] bg_disableBarrierClips skipped: unexpected engine instructions\n");
				return;
			}

			native_pmove_single = game::game_offset(pmove_single_address);
			native_player_trace = game::game_offset(player_trace_address);
			trace_handlers = game::game_offset(trace_handlers_address);
			utils::hook::call(game::game_offset(pmove_single_call), pmove_single_stub);
			utils::hook::call(game::game_offset(ladder_trace_call), ladder_trace_stub);
			utils::hook::nop(game::game_offset(beam_handler_load), 7);
			utils::hook::call(game::game_offset(beam_handler_load), beam_handler_stub);
			for (const auto address : prone_mask_pushes)
				utils::hook::call(game::game_offset(address), prone_mask_stub);

			scheduler::once([]
			{
				bg_disable_barrier_clips = dvars::Dvar_RegisterBool("bg_disableBarrierClips", false,
					"Disable player collision with out of bound barriers.", game::dvar_flags::replicated);
			}, scheduler::main);
		}
	};
}

REGISTER_COMPONENT(barrier_clips::component)
