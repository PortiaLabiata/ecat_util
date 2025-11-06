#include <feedback/logger.hpp>
#include "side_panel.hpp"

void IfaceList::scan() {
	adapters.clear();
	ec_adapter *head, *adapter;
	head = adapter = ec_find_adapters();
	while (adapter != nullptr) {
		adapters.emplace_back(adapter->name, false);
		adapter = adapter->next;
	}
	Log::logstream() << "Found " << adapters.size() << " adapters";
	ec_free_adapters(head);
}

SidePanel::SidePanel() {
	master_view = std::make_unique<MasterViewList>();
	slave_view_regs = SlaveView::construct<SlaveViewRegisters>();
	iface_list.scan();
}

void MasterViewList::render() {
	ImGui::BeginTable("Slaves", 3);

	ImGui::TableSetupColumn("Address");
	ImGui::TableSetupColumn("Name");
	ImGui::TableSetupColumn("Select");
	ImGui::TableHeadersRow();

	auto ptr = obj.lock();
	if (ptr == nullptr) {
		ImGui::EndTable();
		return;
	}

	auto slaves = ptr->get_slaves();
	bool selected_slaves[slaves.size()] = {0};
	for (size_t i = 0; i < slaves.size(); i++) {
		auto slave_info = slaves[i]->get_slaveinfo();
		ImGui::TableNextColumn(); ImGui::Text("0x%x", slave_info.configadr);
		ImGui::TableNextColumn(); ImGui::Text("%s", slave_info.name);
		ImGui::TableNextColumn(); 

		ImGui::PushID(&slave_info);
		if (ImGui::RadioButton("", selected_slaves[i])) {
			selected_slaves[i] = true;
			select_slave(i);
		}
		ImGui::PopID();
	}

	ImGui::EndTable();
}

void SidePanel::render_main_menu() {
	if (ImGui::BeginMainMenuBar()) {
		if (ImGui::BeginMenu("File")) {
			if (ImGui::BeginMenu("Connect")) {
				for (auto& pair : iface_list) {
					ImGui::MenuItem(pair.first.c_str(), NULL, &pair.second);
				}
				ImGui::Separator();
				if (ImGui::MenuItem("Rescan")) {
					iface_list.scan();
				}
				ImGui::EndMenu();
			}
			ImGui::MenuItem("Exit");
			ImGui::EndMenu();
		}
		ImGui::EndMainMenuBar();
	}
	for (auto& pair : iface_list) {
		if (!pair.second) continue;

		if (ecat_master != nullptr) {
			ecat_master.reset();
		}
		ecat_master = std::make_shared<ECATMaster>(pair.first.c_str());	
		master_view->set_object(ecat_master);
		ecat_master->scan_bus();
		pair.second = false;
	}
}

void SidePanel::render_log() {
	
}

void SlaveViewRegisters::render() {
	if (obj.expired()) return;
	const auto& slave_info = obj.lock()->get_slaveinfo();
	ImGui::BeginTable("Slave registers", 2);
	ImGui::TableNextColumn(); ImGui::Text("Configured address");
	ImGui::TableNextColumn(); ImGui::Text("0x%x", slave_info.configadr);
	ImGui::EndTable();
}

void SidePanel::render() {
	ImGui::Begin("Configuration");

	render_main_menu();
	master_view->render();
	slave_view_regs->render();

	ImGui::End();
}
