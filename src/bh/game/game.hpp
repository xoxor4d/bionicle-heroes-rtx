#pragma once
#include "structs.hpp"

namespace bh::game
{
	// --------------
	// game variables

	extern DWORD* d3d_dev_addr;

	inline IDirect3DDevice9* get_d3d_device() {
		return reinterpret_cast<IDirect3DDevice9*>(*d3d_dev_addr);
	}

	// --------------
	// game functions


	// --------------
	// game asm offsets

	extern uint32_t frustum_culling_addr;
	extern uint32_t portal_culling_addr;

	// ---

	extern void init_game_addresses();
}
