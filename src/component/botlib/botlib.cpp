#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "component/engine/console/command.hpp"
#include "component/engine/console/console.hpp"
#include "component/utils/scheduler.hpp"

#include "game/game.hpp"
#include "game/dvars.hpp"
#include "botlib.hpp"
#include "component/player_limit.hpp"

#include <utils/hook.hpp>

#include "component/botlib/jb_bots.hpp"
#include "component/botlib/navgen/overlay.hpp"

#include <mutex>

namespace botlib
{
	static std::atomic<game::dvar_s*> bots_ai{ nullptr };

	static std::timed_mutex bots_mutex;

	static utils::hook::detour g_run_frame_hook;
	static utils::hook::detour player_die_hook;

	static void __cdecl g_run_frame_stub(const int level_time)
	{
		if (active())
		{
			std::lock_guard lock(bots_mutex);
			jb::bots::RunFrame();
		}
		g_run_frame_hook.invoke<void>(level_time);
	}

	static int __cdecl player_die_stub(jb::gentity_s* self, void* inflictor, jb::gentity_s* attacker, const int damage,
		const int unknown, const int means_of_death, const int weapon, void* direction, const int hit_location, const int time_offset)
	{
		const bool track = active();
		const int pm_type = track ? jb::bots::PmTypeOf(self) : -1;
		const int result = player_die_hook.invoke<int>(self, inflictor, attacker, damage, unknown,
			means_of_death, weapon, direction, hit_location, time_offset);
		if (track) jb::bots::OnPlayerDie(self, attacker, weapon, pm_type);
		return result;
	}

	static std::array<float, 4> unpack_color(const unsigned int color)
	{
		return { (color & 0xFF) / 255.0f, ((color >> 8) & 0xFF) / 255.0f,
			((color >> 16) & 0xFF) / 255.0f, ((color >> 24) & 0xFF) / 255.0f };
	}

	static void draw_quad(const float* corners, const float* color, game::Material* material)
	{
		const auto address = game::game_offset(0x103BFF80);
		__asm
		{
			pushad
			push material
			push color
			mov esi, corners
			xor eax, eax
			call address
			add esp, 8
			popad
		}
	}

	static void draw_overlay()
	{
		if (!active()) return;
		RECT client{};
		const auto window = *game::main_window.get();
		if (!window || !GetClientRect(window, &client) || client.right <= 0 || client.bottom <= 0) return;

		std::unique_lock lock(bots_mutex, std::defer_lock);
		if (!lock.try_lock_for(8ms)) return;

		static const jb::bots::navgen::OverlayPainter painter{
			[](const float from_x, const float from_y, const float to_x, const float to_y, const float thickness, const unsigned int color)
			{
				const float dx = to_x - from_x, dy = to_y - from_y;
				const float length = std::sqrt(dx * dx + dy * dy);
				if (length < 0.5f) return;
				const float nx = -dy / length * thickness * 0.5f, ny = dx / length * thickness * 0.5f;
				const float corners[8]{ from_x - nx, from_y - ny, to_x - nx, to_y - ny, to_x + nx, to_y + ny, from_x + nx, from_y + ny };
				draw_quad(corners, unpack_color(color).data(), game::Material_RegisterHandle("white"));
			},
			[](const float x, const float y, const float size, const unsigned int color)
			{
				const float half = size * 0.5f;
				const float corners[8]{ x - half, y - half, x + half, y - half, x + half, y + half, x - half, y + half };
				draw_quad(corners, unpack_color(color).data(), game::Material_RegisterHandle("white"));
			},
			[](const float x, const float y, const unsigned int color, const char* text)
			{
				auto* const font = game::R_RegisterFont("fonts/consolefont");
				if (!font) return;
				game::R_AddCmdDrawText(text, 0x7FFFFFFF, font, x, y + font->pixelHeight, 1.0f, 1.0f, 0.0f, unpack_color(color).data(), 0);
			},
		};
		jb::bots::navgen::DrawOverlay(painter, static_cast<float>(client.right), static_cast<float>(client.bottom));
	}

	static void install_host()
	{
		jb::host.findDvar = [](const char* name)
		{
			return reinterpret_cast<jb::dvar_t*>(game::Dvar_FindVar(name));
		};
		jb::host.setDvarFromString = [](const char* name, const char* value)
		{
			game::Dvar_SetFromStringByName(name, value);
		};
		jb::host.registerInt = [](const char* name, const int value, const int min, const int max, const char* description)
		{
			return reinterpret_cast<jb::dvar_t*>(dvars::Dvar_RegisterInt(name, description, value, min, max, game::dvar_flags::none));
		};
		jb::host.addCommand = [](const char* name, void (*callback)())
		{
			command::add(name, std::function<void()>(callback));
		};
		jb::host.commandArgCount = []() { return command::params{}.size(); };
		jb::host.commandArg = [](const int index) { return command::params{}.get(index); };
		jb::host.addText = [](const char* text) { game::Cbuf_AddText(0, text); };
		jb::host.print = [](const char* text) { console::info("%s\n", text); };
	}

	static bool matches(const std::uintptr_t address, const std::initializer_list<std::uint8_t> bytes)
	{
		return std::equal(bytes.begin(), bytes.end(), reinterpret_cast<const std::uint8_t*>(address));
	}

	bool active()
	{
		const auto* const dvar = bots_ai.load();
		return dvar && dvar->current.integer != 0;
	}

	bool think(const std::uintptr_t client)
	{
		return active() && jb::bots::Think(reinterpret_cast<jb::client_t*>(client));
	}

	void add_bots(const int count)
	{
		const int wanted = std::clamp(jb::bots::DesiredBotCount() + count, 0, player_limit::capacity() - 1);
		jb::bots::SetDesiredBotCount(wanted);
		console::info("addbot: keeping %d bot(s) in the match\n", wanted);
	}

	void remove_bots()
	{
		jb::bots::SetDesiredBotCount(0);
		console::info("addbot: removing all bots\n");
	}

	class component final : public component_interface
	{
	public:
		void post_load() override
		{
			const auto run_frame = game::game_offset(0x101AC360);
			const auto player_die = game::game_offset(0x10170730);
			if (!matches(run_frame, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 })
				|| !matches(player_die, { 0x51, 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x10 }))
			{
				console::error("botlib: unsupported jb_mp_s.dll, bots_ai is unavailable\n");
				return;
			}

			install_host();
			g_run_frame_hook.create(run_frame, g_run_frame_stub);
			player_die_hook.create(player_die, player_die_stub);

			scheduler::once([]
			{
				jb::bots::Install(player_limit::capacity());
				jb::bots::navgen::RegisterOverlayDvars();
				bots_ai = dvars::Dvar_RegisterInt("bots_ai",
					"Bot AI: 0 the original bots (bot_difficulty), 1 the newer bots (bots_skill and the other bots_ settings)",
					1, 0, 1, game::dvar_flags::none);
			}, scheduler::main);

			scheduler::loop(draw_overlay, scheduler::renderer);
		}

		void pre_destroy() override
		{
			bots_ai = nullptr;
			g_run_frame_hook.clear();
			player_die_hook.clear();
		}
	};
}

REGISTER_COMPONENT(botlib::component)
