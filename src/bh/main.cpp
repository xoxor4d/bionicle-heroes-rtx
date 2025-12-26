#include "std_include.hpp"
#include <psapi.h>

#include "bh.hpp"
#include "shared/common/flags.hpp"
#include "modules/d3d9ex.hpp"
#include "modules/renderer.hpp"

//#define BLOCK_DISCORDHOOK // also hooks d3d

namespace gta4
{
	std::unordered_set<HWND> wnd_class_list; // so we don't print the same window strings over and over again

	BOOL CALLBACK enum_windows_proc(HWND hwnd, LPARAM lParam)
	{
		DWORD window_pid, target_pid = static_cast<DWORD>(lParam);
		GetWindowThreadProcessId(hwnd, &window_pid);

		if (window_pid == target_pid && IsWindowVisible(hwnd))
		{
			char class_name[256];
			GetClassNameA(hwnd, class_name, sizeof(class_name));

			if (!wnd_class_list.contains(hwnd))
			{
				char debug_msg[256];
				wsprintfA(debug_msg, "> HWND: %p, PID: %u, Class: %s, Visible: %d \n", hwnd, window_pid, class_name, IsWindowVisible(hwnd));
				shared::common::log("Main", debug_msg, shared::common::LOG_TYPE::LOG_TYPE_DEFAULT, false);
				wnd_class_list.insert(hwnd);
			}

			if (std::string_view(class_name).contains("BIONICLE Heroes"s))
			{
				shared::globals::main_window = hwnd;
				return FALSE;
			}
		}

		return TRUE;
	}

	DWORD WINAPI find_game_window_by_class_name([[maybe_unused]] LPVOID lpParam)
	{
		shared::common::console();
		std::uint32_t T = 0;

		char exe_path[MAX_PATH]; GetModuleFileNameA(nullptr, exe_path, MAX_PATH);
		const std::string sha1 = shared::utils::hash_file_sha1(exe_path);

		shared::common::log("Main", "Waiting for window with classname containing 'BIONICLE Heroes'...", shared::common::LOG_TYPE::LOG_TYPE_DEFAULT, false);
		{
			while (!shared::globals::main_window)
			{
				EnumWindows(enum_windows_proc, static_cast<LPARAM>(GetCurrentProcessId()));
				if (!shared::globals::main_window) {
					Sleep(1u); T += 1u;
				}

				if (T >= 30000)
				{
					Beep(300, 100); Sleep(100); Beep(200, 100);
					shared::common::log("Main", "Could not find 'BIONICLE Heroes' Window. Not loading RTX Compatibility Mod.", shared::common::LOG_TYPE::LOG_TYPE_ERROR, true);
					return TRUE;
				}
			}
		}

		if (!shared::common::flags::has_flag("nobeep")) {
			Beep(523, 100);
		}

		// Wait until the first prim was rendered

		T = 0u;
		while (true)
		{
			if (bh::g_rendered_first_primitive) {
				break;
			}

			Sleep(1u); T += 1u;
			if (T >= 6000)
			{
				shared::common::log("Main", "Drawing of first Primitive takes longer then expected.", shared::common::LOG_TYPE::LOG_TYPE_STATUS, true, true);
				shared::common::log("Main", "Proceeding to initiate the Compatibility Mod ...\n", shared::common::LOG_TYPE::LOG_TYPE_STATUS, true);
				break;
			}
		}

		bh::main();
		return 0;
	}
}

BOOL APIENTRY DllMain(HMODULE hmodule, const DWORD ul_reason_for_call, LPVOID)
{
	if (ul_reason_for_call == DLL_PROCESS_ATTACH) 
	{
		shared::common::console();
		shared::globals::setup_dll_module(hmodule);
		shared::globals::setup_exe_module();
		shared::globals::setup_homepath();

		shared::common::set_console_color_blue(true);
		std::cout << "Launching Bionicle Heroes RTX Remix Compatiblity Mod Version [" << COMP_MOD_VERSION_MAJOR << "." << COMP_MOD_VERSION_MINOR << "." << COMP_MOD_VERSION_PATCH << "]\n";
		std::cout << "> Compiled On : " + std::string(__DATE__) + " " + std::string(__TIME__) + "\n";
		std::cout << "> https://github.com/xoxor4d/gta4-rtx\n\n";
		shared::common::set_console_color_default();

		if (const auto MH_INIT_STATUS = MH_Initialize(); MH_INIT_STATUS != MH_STATUS::MH_OK)
		{
			shared::common::log("Main", std::format("MinHook failed to initialize with code: {:d}", static_cast<int>(MH_INIT_STATUS)), shared::common::LOG_TYPE::LOG_TYPE_ERROR, true);
			return TRUE;
		}

#ifdef BLOCK_DISCORDHOOK
		MH_CreateHook(&LoadLibraryA, &LoadLibraryA_hk, reinterpret_cast<LPVOID*>(&LoadLibraryA_og));
		MH_CreateHook(&LoadLibraryW, &LoadLibraryW_hk, reinterpret_cast<LPVOID*>(&LoadLibraryW_og));
		MH_EnableHook(MH_ALL_HOOKS);
#endif

		bh::game::init_game_addresses();

		shared::common::loader::module_loader::register_module(std::make_unique<bh::d3d9ex>());
		//shared::common::loader::module_loader::register_module(std::make_unique<bh::comp_settings>());

		if (const auto t = CreateThread(nullptr, 0, gta4::find_game_window_by_class_name, nullptr, 0, nullptr); t) {
			CloseHandle(t);
		}
	}

	return TRUE;
}