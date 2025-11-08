#include <imgui.h>
#include "coe_panel.hpp"

void CoEPanel::render() {
	if (!render_flag) return;
	ImGui::Begin("CoE", &render_flag);

	ImGui::End();
}
