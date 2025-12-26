#include "std_include.hpp"
#include "structs.hpp"
#include "shared/common/flags.hpp"

namespace bh::game
{
	// --------------
	// game variables

	DWORD* d3d_dev_addr = nullptr;


	// --------------
	// game functions


	// --------------
	// game asm offsets

	uint32_t frustum_culling_addr = 0u;
	uint32_t portal_culling_addr = 0u;

	// --------------

#define PATTERN_OFFSET_SIMPLE(var, pattern, byte_offset, static_addr) \
		if (const auto offset = shared::utils::mem::find_pattern(##pattern, byte_offset, #var, use_pattern, static_addr); offset) { \
			(var) = offset; found_pattern_count++; \
		} total_pattern_count++;

#define PATTERN_OFFSET_DWORD_PTR_CAST_TYPE(var, type, pattern, byte_offset, static_addr) \
		if (const auto offset = shared::utils::mem::find_pattern(##pattern, byte_offset, #var, use_pattern, static_addr); offset) { \
			(var) = (type)*(DWORD*)offset; found_pattern_count++; \
		} total_pattern_count++;

	// init any adresses here
	void init_game_addresses()
	{
		
		const bool use_pattern = !shared::common::flags::has_flag("no_pattern");
		if (use_pattern) {
			shared::common::log("Game", "Getting offsets ...", shared::common::LOG_TYPE::LOG_TYPE_DEFAULT, false);
		}

		std::uint32_t total_pattern_count = 0u;
		std::uint32_t found_pattern_count = 0u;

#pragma region GAME_VARIABLES

#pragma endregion // end GAME_VARIABLES


		// ---
#pragma region GAME_FUNCTIONS

#pragma endregion // end GAME_FUNCTIONS


		// ---
#pragma region GAME_ASM_OFFSETS

		PATTERN_OFFSET_SIMPLE(frustum_culling_addr, "75 ? 5D B8", 0, 0x53DAB2);
		PATTERN_OFFSET_SIMPLE(portal_culling_addr, "75 ? 53 E8 ? ? ? ? 83 C4 ? 5D", 0, 0x540B66);

#pragma endregion // end GAME_ASM_OFFSETS

		if (use_pattern)
		{
			if (found_pattern_count == total_pattern_count) {
				shared::common::log("Game", std::format("Found all '{:d}' Patterns.", total_pattern_count), shared::common::LOG_TYPE::LOG_TYPE_GREEN, true);
			}
			else
			{
				shared::common::log("Game", std::format("Only found '{:d}' out of '{:d}' Patterns.", found_pattern_count, total_pattern_count), shared::common::LOG_TYPE::LOG_TYPE_ERROR, true);
				shared::common::log("Game", ">> Please create an issue on GitHub and attach this console log and information about your game (version, platform etc.)\n", shared::common::LOG_TYPE::LOG_TYPE_STATUS, true);
			}
		}
	}

#undef PATTERN_OFFSET_SIMPLE

}
