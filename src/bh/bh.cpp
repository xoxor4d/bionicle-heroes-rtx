#include "std_include.hpp"

#include "modules/dinput_hook.hpp"
#include "modules/imgui.hpp"
#include "modules/renderer.hpp"
#include "shared/common/flags.hpp"
#include "shared/common/remix_api.hpp"

namespace bh
{
	void on_begin_scene_cb()
	{
		static auto im = imgui::get();

		renderer::get()->m_triggered_remix_injection = false; 

		if (!tex_addons::initialized) {
			tex_addons::init_texture_addons();
		}

		// camera setup
		{
			shared::globals::d3d_device->SetTransform(D3DTS_WORLD, &shared::globals::IDENTITY);

/*			const auto vp = game::pViewports; //reinterpret_cast<game::g_viewports2*>(0x118D7F0);
			if (vp->sceneviewport)
			{
				shared::globals::d3d_device->SetTransform(D3DTS_VIEW, &vp->sceneviewport->view);
				shared::globals::d3d_device->SetTransform(D3DTS_PROJECTION, &vp->sceneviewport->proj);
			}*/
		}
	}

	void main()
	{
		// init remix api
		shared::common::remix_api::initialize(nullptr, nullptr, nullptr, false);

		shared::common::loader::module_loader::register_module(std::make_unique<imgui>());
		shared::common::loader::module_loader::register_module(std::make_unique<renderer>());
		shared::common::loader::module_loader::register_module(std::make_unique<dinput>());


		MH_EnableHook(MH_ALL_HOOKS);
	}
}
