#pragma once
#include "shared/imgui/imgui_helper.hpp"

namespace bh
{
	class imgui final : public shared::common::loader::component_module
	{
	public:
		imgui();

		static inline imgui* p_this = nullptr;
		static imgui* get() { return p_this; }

		static void on_present();

		void devgui();
		bool input_message(UINT message_type, WPARAM wparam, LPARAM lparam);

		bool m_initialized_device = false;

		void style_xo();

		ImVec4 ImGuiCol_ButtonGreen = ImVec4(0.3f, 0.4f, 0.05f, 0.7f);
		ImVec4 ImGuiCol_ButtonYellow = ImVec4(0.4f, 0.3f, 0.1f, 0.8f);
		ImVec4 ImGuiCol_ButtonRed = ImVec4(0.48f, 0.15f, 0.15f, 1.00f);
		ImVec4 ImGuiCol_ContainerBackground = ImVec4(0.220f, 0.220f, 0.220f, 0.863f);
		ImVec4 ImGuiCol_ContainerBorder = ImVec4(0.099f, 0.099f, 0.099f, 0.901f);
		Vector m_debug_vector = { 0.0f, 0.0f, 0.0f };
		Vector m_debug_vector2 = { 0.0f, 0.0f, 0.0f };

		Vector m_debug_vector3 = { 0.0f, 0.0f, 0.0f };
		Vector m_debug_vector4 = { 0.0f, 0.0f, 0.0f };
		Vector m_debug_vector5 = { 0.0f, 0.0f, 0.0f };

		D3DXMATRIX m_debug_mtx02;
		D3DXMATRIX m_debug_mtx03;

		bool m_dbg_debug_bool01 = false;
		bool m_dbg_debug_bool02 = false;
		bool m_dbg_debug_bool03 = false;
		bool m_dbg_debug_bool04 = false;
		bool m_dbg_debug_bool05 = false;
		int m_dbg_int_01 = -1;
		int m_dbg_int_02 = -1;

		bool m_dbg_toggle_ff = false;
		bool m_dbg_allow_ff_when_normals_present = true;
		bool m_dbg_allow_ff_when_skinned = false;
		bool m_dbg_ignore_drawprimitive = false;

		bool m_allow_ff_on_sky = true;
		bool m_allow_ff_on_tree = true;

		bool m_dbg_disable_anticull_frustum = false;
		bool m_dbg_disable_anticull_portals = false;

		// shader hash specific settings
		std::set<uint32_t> m_shader_force_no_ff;  // shaders that should never use fixed function

		// check if shader should not use FF
		bool should_shader_use_ff(uint32_t shader_hash) const {
			return !m_shader_force_no_ff.contains(shader_hash);
		}

		// -----

		class ImGuiStats
		{
		private:
			static inline bool m_tracking_enabled = false;

		public:
			bool is_tracking_enabled() const {
				return m_tracking_enabled;
			}

			void enable_tracking(const bool state)
			{
				// reset stats once when tracking gets disabled
				if (!state && m_tracking_enabled) {
					this->reset_stats();
				}

				m_tracking_enabled = state;
			}

			class StatObj
			{
			public:
				enum class Mode
				{
					Single = 0,
					ConditionalCheck = 1,
				};

				StatObj(Mode mode) : m_mode(mode) {};

				auto& get_mode() const { return m_mode; }
				auto& get_total() const { return m_num_total; }
				auto& get_successful() const { return m_num_successful; }

				void track_single()
				{
					if (m_tracking_enabled) {
						++m_num_total;
					}
				}

				bool track_check(const bool is_success = false)
				{
					if (m_tracking_enabled) 
					{
						if (!is_success) {
							++m_num_total;
						}
						else {
							++m_num_successful;
						}
					}

					return true;
				}

				void reset()
				{
					m_num_total = 0u;
					m_num_successful = 0u;
				}

				Mode m_mode = Mode::Single;

			private:
				std::uint32_t m_num_total{ 0 };
				std::uint32_t m_num_successful{ 0 };
			};

			StatObj _drawcall_prim = { StatObj::Mode::Single };
			StatObj _drawcall_prim_incl_ignored = { StatObj::Mode::Single };
			StatObj _drawcall_using_vs = { StatObj::Mode::Single };

			StatObj _drawcall_indexed_prim{ StatObj::Mode::Single };
			StatObj _drawcall_indexed_prim_incl_ignored = { StatObj::Mode::Single };

			StatObj _drawcall_indexed_prim_using_vs = { StatObj::Mode::Single };


			ImGuiStats()
			{
				m_stat_list.emplace_back("DrawPrim Calls", &_drawcall_prim);
				m_stat_list.emplace_back("DrawPrim +Ignored", &_drawcall_prim_incl_ignored);
				m_stat_list.emplace_back("DrawPrim VS", &_drawcall_using_vs);

				m_stat_list.emplace_back();
				m_stat_list.emplace_back("DrawIndexedPrim Calls", &_drawcall_indexed_prim);
				m_stat_list.emplace_back("DrawIndexedPrim +Ignored", &_drawcall_indexed_prim_incl_ignored);
				m_stat_list.emplace_back("DrawIndexedPrim VS", &_drawcall_indexed_prim_using_vs);
			}

			void draw_stats();

			void reset_stats()
			{
				for (auto& p : m_stat_list) 
				{
					if (p.second) {
						p.second->reset();
					}
				}
			}

		private:
			std::vector<std::pair<const char*, StatObj*>> m_stat_list;

			void display_single_stat(const char* name, const StatObj& stat);
		};

		ImGuiStats m_stats = {};
		


		static bool is_initialized()
		{
			if (const auto im = imgui::get(); im && im->m_initialized){
				return true;
			}
			return false;
		}

	private:
		void tab_about();
		void tab_dev();
		bool m_im_window_focused = false;
		bool m_im_window_hovered = false;
		std::string m_devgui_custom_footer_content;

		bool m_initialized = false;

		static void questionmark(const char* desc)
		{
			ImGui::TextDisabled("(?)");
			if (ImGui::BeginItemTooltip())
			{
				ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
				ImGui::TextUnformatted(desc);
				ImGui::PopTextWrapPos();
				ImGui::EndTooltip();
			}
		}
	};
}
