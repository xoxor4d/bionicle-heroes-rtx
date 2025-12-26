#include "std_include.hpp"
#include "renderer.hpp"

#include "d3d9ex.hpp"
#include "imgui.hpp"
#include "shared/common/flags.hpp"
#include "shared/common/shader_cache.hpp"

namespace bh
{
	bool g_rendered_first_primitive = false;

	namespace tex_addons
	{
		bool initialized = false;
		LPDIRECT3DTEXTURE9 sky = nullptr;
		LPDIRECT3DTEXTURE9 white01 = nullptr;
		LPDIRECT3DTEXTURE9 white02 = nullptr;
		LPDIRECT3DTEXTURE9 berry = nullptr;

		void init_texture_addons(bool release)
		{
			if (release)
			{
				if (tex_addons::sky) tex_addons::sky->Release();
				if (tex_addons::white01) tex_addons::white01->Release();
				if (tex_addons::white02) tex_addons::white02->Release();
				if (tex_addons::berry) tex_addons::berry->Release();
				return;
			}

			shared::common::log("Renderer", "Loading CompMod Textures ...", shared::common::LOG_TYPE::LOG_TYPE_DEFAULT, false);

			auto load_texture = [](IDirect3DDevice9* dev, const char* path, LPDIRECT3DTEXTURE9* tex)
				{
					HRESULT hr;
					hr = D3DXCreateTextureFromFileA(dev, path, tex);
					if (FAILED(hr)) shared::common::log("Renderer", std::format("Failed to load {}", path), shared::common::LOG_TYPE::LOG_TYPE_ERROR, true);
				};

			const auto dev = shared::globals::d3d_device;
			load_texture(dev, "rtx_comp\\textures\\sky.png", &tex_addons::sky);
			load_texture(dev, "rtx_comp\\textures\\white01.png", &tex_addons::white01);
			load_texture(dev, "rtx_comp\\textures\\white02.png", &tex_addons::white02);
			load_texture(dev, "rtx_comp\\textures\\berry.png", &tex_addons::berry);
			tex_addons::initialized = true;
		}
	}

	drawcall_mod_context& setup_context(IDirect3DDevice9* dev)
	{
		auto& ctx = renderer::dc_ctx;

		if (ctx.info.is_dirty) {
			ctx.reset_context();
		}

		ctx.info.device_ptr = dev;
		return ctx;
	}

	// ----

	HRESULT renderer::on_draw_primitive(IDirect3DDevice9* dev, const D3DPRIMITIVETYPE& PrimitiveType, const UINT& StartVertex, const UINT& PrimitiveCount)
	{
		// needed for comp mod initialization 
		if (!g_rendered_first_primitive) {
			g_rendered_first_primitive = true;
		}

		if (!is_initialized() || shared::globals::imgui_is_rendering) {
			return dev->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount);
		}

		const auto im = imgui::get();

		if (im->m_dbg_ignore_drawprimitive) {
			return S_OK;
		}

		
		im->m_stats._drawcall_prim_incl_ignored.track_single();
		auto& ctx = setup_context(dev);

		//dev->SetTransform(D3DTS_WORLD, &shared::globals::IDENTITY);

		// ---------
		// draw

		auto hr = S_OK;

		// do not render next surface if set
		if (!ctx.modifiers.do_not_render) 
		{
			hr = dev->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount);
			im->m_stats._drawcall_prim.track_single();
			im->m_stats._drawcall_using_vs.track_single();
		}

		// ---------
		// post draw

		if (!im->m_dbg_ignore_drawprimitive && !ctx.info.is_dirty)
		{
			ctx.restore_all(dev);
			ctx.reset_context();
		}

		return hr;
	}

	HRESULT renderer::on_draw_indexed_prim(IDirect3DDevice9* dev, const D3DPRIMITIVETYPE& PrimitiveType, const INT& BaseVertexIndex, const UINT& MinVertexIndex, const UINT& NumVertices, const UINT& startIndex, const UINT& primCount)
	{
		if (!is_initialized() || shared::globals::imgui_is_rendering) {
			return dev->DrawIndexedPrimitive(PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
		}

		auto& ctx = setup_context(dev);
		const auto im = imgui::get();
		bool render_with_ff = false;

		if (!shared::globals::imgui_is_rendering)
		{
			im->m_stats._drawcall_indexed_prim_incl_ignored.track_single();

			if (ctx.modifiers.do_not_render) {
				return S_OK;
			}

			render_with_ff = !im->m_dbg_toggle_ff;

			//shared::utils::lookat_vertex_decl(dev);

			// check shader and vertex declaration
			uint32_t current_shader_hash = 0;
			IDirect3DVertexShader9* current_shader = nullptr;
			if (SUCCEEDED(dev->GetVertexShader(&current_shader)) && current_shader) 
			{
				current_shader_hash = shared::common::g_shader_cache.get_shader_hash(current_shader);

				// record vertex declaration for current shader (for filtering)
				IDirect3DVertexDeclaration9* current_decl = nullptr;
				if (SUCCEEDED(dev->GetVertexDeclaration(&current_decl)) && current_decl) {
					shared::common::g_shader_cache.record_vertex_decl(current_shader, current_decl);
					current_decl->Release();
				}

				// sky
				if (!im->m_allow_ff_on_sky && current_shader_hash == 0x5479CD21) {
					render_with_ff = false;
				}

				// fol
				if (!im->m_allow_ff_on_tree && current_shader_hash == 0x54A0A413) {
					render_with_ff = false;
				}

				// check if we should ignore this vertex declaration
				// (NORMAL not FLOAT3, or has BLENDWEIGHT/BLENDINDICES)

				if (current_shader_hash != 0 && 
					shared::common::g_shader_cache.should_ignore_vertex_decl(current_shader_hash, im->m_dbg_allow_ff_when_normals_present, im->m_dbg_allow_ff_when_skinned)) 
				{
					render_with_ff = false;
				}

				current_shader->Release();
			}

			// per-shader override: if shader is marked to force no FF, disable FF
			if (current_shader_hash != 0 && !im->should_shader_use_ff(current_shader_hash)) {
				render_with_ff = false;
			}

			if (render_with_ff && ctx.info.uses_world_transform)
			{
				ctx.save_vs(dev);
				dev->SetVertexShader(nullptr);
				dev->SetTransform(D3DTS_WORLD, &ctx.info.world_transform);
			}
		}

		// ---------
		// draw

		auto hr = S_OK;

		// do not render next surface if set
		if (!ctx.modifiers.do_not_render) 
		{
			hr = dev->DrawIndexedPrimitive(PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);

			if (!shared::globals::imgui_is_rendering) {
				im->m_stats._drawcall_indexed_prim.track_single();
			}

			if (!render_with_ff) {
				im->m_stats._drawcall_indexed_prim_using_vs.track_single();
			}
		}

		// ---------
		// post draw

		ctx.restore_all(dev);
		ctx.reset_context();
	
		return hr;
	}

	void renderer::manually_trigger_remix_injection(IDirect3DDevice9* dev)
	{
		if (!m_triggered_remix_injection)
		{
			auto& ctx = dc_ctx;

			dev->SetRenderState(D3DRS_FOGENABLE, FALSE);

			ctx.save_vs(dev);
			dev->SetVertexShader(nullptr);
			ctx.save_ps(dev);
			dev->SetPixelShader(nullptr); // needed

			ctx.save_rs(dev, D3DRS_ZWRITEENABLE);
			dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE); // required - const bool zWriteEnabled = d3d9State().renderStates[D3DRS_ZWRITEENABLE]; -> if (isOrthographic && !zWriteEnabled)


			struct CUSTOMVERTEX
			{
				float x, y, z, rhw;
				D3DCOLOR color;
			};

			const auto color = D3DCOLOR_COLORVALUE(0, 0, 0, 0);
			const auto w = -0.49f;
			const auto h = -0.495f;

			CUSTOMVERTEX vertices[] =
			{
				{ -0.5f, -0.5f, 0.0f, 1.0f, color }, // tl
				{     w, -0.5f, 0.0f, 1.0f, color }, // tr
				{ -0.5f,     h, 0.0f, 1.0f, color }, // bl
				{     w,     h, 0.0f, 1.0f, color }  // br
			};

			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(CUSTOMVERTEX));

			ctx.restore_vs(dev);
			ctx.restore_ps(dev);
			ctx.restore_render_state(dev, D3DRS_ZWRITEENABLE);
			m_triggered_remix_injection = true;
		}
	}

	// ---

	renderer::renderer()
	{
		p_this = this;

		shared::utils::hook::nop(game::frustum_culling_addr, 2); // 0x53DAB2 - disable frustum culling
		shared::utils::hook::nop(game::portal_culling_addr, 2); // 0x540B66 - disable portal culling

		// -----
		m_initialized = true;
		shared::common::log("Renderer", "Module initialized.", shared::common::LOG_TYPE::LOG_TYPE_DEFAULT, false);
	}
}
