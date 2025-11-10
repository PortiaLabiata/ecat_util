#include <imgui.h>
#include <ecat/util.hpp>
#include "coe_panel.hpp"

CoEPanel::CoEPanel() {
	od_slave_view = SlaveView::construct<ODSlaveView>();
}

void ODSlaveView::render() {
	ImGui::BeginTable("OD", 4);
	
	ImGui::TableSetupColumn("Index");
	ImGui::TableSetupColumn("Type");
	ImGui::TableSetupColumn("Name");
	ImGui::TableSetupColumn("Value");
	ImGui::TableHeadersRow();

	auto ptr = obj.lock();
	if (ptr != nullptr) {
		auto od = ptr->get_od();

		for (size_t i = 0; i < od.Entries; i++) {
			ImGui::TableNextColumn(); ImGui::Text("0x%x", od.Index[i]);	
			ImGui::TableNextColumn(); ImGui::Text("%s", EC::otype_to_str(od.ObjectCode[i]));	
			ImGui::TableNextColumn(); ImGui::Text("%s", od.Name[i]);	
			ImGui::TableNextColumn(); ImGui::Text("0x0");	
		}

	} 
	ImGui::EndTable();

	if (ImGui::Button("Download OD")) {
		ptr->download_od();
	}
}

void CoEPanel::render() {
	if (!render_flag) return;
	ImGui::Begin("CoE", &render_flag);

	od_slave_view->render();

	ImGui::End();
}
