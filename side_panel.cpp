#include <feedback/logger.hpp>
#include "side_panel.hpp"
#include "ecat/util.hpp"

#define TABLE_ENTRY(__NAME__, __FMT__, __VAL__) ImGui::TableNextColumn(); ImGui::Text(__NAME__); ImGui::TableNextColumn(); ImGui::Text(__FMT__, __VAL__)
#define TABLE_SEPARATOR() ImGui::TableNextColumn(); ImGui::Separator(); ImGui::TableNextColumn(); ImGui::Separator();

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
	slave_view_state = SlaveView::construct<SlaveViewState>();
	iface_list.scan();
}

void MasterViewList::render() {
	ImGui::BeginTable("Slaves", 3, ImGuiTableFlags_Borders);

	ImGui::TableSetupColumn("Address");
	ImGui::TableSetupColumn("Name");
	ImGui::TableSetupColumn("Select");
	ImGui::TableHeadersRow();

	auto ptr = obj.lock();
	if (ptr == nullptr) {
		for (size_t i = 0; i < 5; i++) {
			ImGui::TableNextColumn(); ImGui::TextUnformatted("");
			ImGui::TableNextColumn(); ImGui::TextUnformatted("");
			ImGui::TableNextColumn(); ImGui::TextUnformatted("");
		}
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

		ImGui::PushID(i);
		if (ImGui::RadioButton("", selected_slaves[i])) {
			selected_slaves[i] = true;
			select_slave(i);
		}
		ImGui::PopID();
	}
	for (size_t i = 0; i < 5 - slaves.size(); i++) {
		ImGui::TableNextColumn(); ImGui::TextUnformatted("");
		ImGui::TableNextColumn(); ImGui::TextUnformatted("");
		ImGui::TableNextColumn(); ImGui::TextUnformatted("");
	}

	ImGui::EndTable();
}

void SidePanel::render_main_menu() {
	static ParamManager *param_manager = ParamManager::get_singleton();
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
			if (ImGui::MenuItem("Parameters")) param_manager->render_flag = true;
			if (ImGui::MenuItem("Exit")) std::exit(0);
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("View")) {
			if (ImGui::MenuItem("CoE")) coe_panel.render_flag = true;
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
		while (!ecat_master->inited()) ;
		if (autoscan.get()) ecat_master->scan_bus();
		pair.second = false;
	}
}

void SlaveViewRegisters::render() {
	if (obj.expired()) return;
	const auto& slave_info = obj.lock()->get_slaveinfo();
	ImGui::BeginTable("Slave registers", 2);
	TABLE_ENTRY("Configured address", "0x%x", slave_info.configadr);
	TABLE_ENTRY("Name", "%s", slave_info.name);
	TABLE_ENTRY("Manufac. ID", "0x%x", slave_info.eep_man);
	TABLE_ENTRY("Rev. ID", "0x%x", slave_info.eep_rev);
	TABLE_ENTRY("SN", "0x%x", slave_info.eep_ser);
	TABLE_ENTRY("DType", "0x%x", slave_info.Dtype);
	TABLE_ENTRY("Active ports", "%d", slave_info.activeports);
	TABLE_ENTRY("Consumed ports", "%d", slave_info.consumedports);
	TABLE_ENTRY("Has DC", "%s", slave_info.hasdc ? "YES" : "NO");
	TABLE_ENTRY("FMMU0 func.", "%s", EC::fmmu_to_str(slave_info.FMMU0func));
	TABLE_ENTRY("FMMU1 func.", "%s", EC::fmmu_to_str(slave_info.FMMU1func));
	TABLE_ENTRY("FMMU2 func.", "%s", EC::fmmu_to_str(slave_info.FMMU2func));
	TABLE_ENTRY("FMMU3 func.", "%s", EC::fmmu_to_str(slave_info.FMMU3func));
	TABLE_ENTRY("MbX protocols", "%s", EC::mb_to_str(slave_info.mbx_proto).c_str());
	TABLE_ENTRY("CoE details", "0x%x", slave_info.CoEdetails);
	TABLE_ENTRY("SoE details", "0x%x", slave_info.SoEdetails);
	TABLE_ENTRY("EoE details", "0x%x", slave_info.EoEdetails);
	TABLE_ENTRY("FoE details", "0x%x", slave_info.FoEdetails);
	ImGui::EndTable();
}

ec_state SlaveViewState::render_fsm_controls() {
	static ec_state requested_state = EC_STATE_NONE;
	ImVec2 button_size = ImVec2{ImGui::GetFontSize() * 5, ImGui::GetFontSize() * 3};
	if (ImGui::Button("Init", button_size)) 	requested_state = EC_STATE_INIT;
	ImGui::SameLine(); 
	if (ImGui::Button("PreOp", button_size)) 	requested_state = EC_STATE_PRE_OP;
	if (ImGui::Button("SafeOp", button_size)) 	requested_state = EC_STATE_SAFE_OP;
	ImGui::SameLine(); 
	if (ImGui::Button("Op", button_size)) 		requested_state = EC_STATE_OPERATIONAL;
	if (ImGui::Button("Boot", button_size)) 	requested_state = EC_STATE_BOOT;
	return requested_state;
}

void SlaveViewState::render() {
	const auto slave = obj.lock();
	const auto& slave_info = slave->get_slaveinfo();
	ImVec2 button_size = ImVec2{ImGui::GetFontSize() * 5, ImGui::GetFontSize() * 3};

	ImGui::BeginGroup();
	auto requested_state = render_fsm_controls();
	static ec_state prev_req_state = EC_STATE_NONE;

	if (requested_state != prev_req_state) {
		slave->set_state(requested_state, fsm_timeout.get());
		prev_req_state = requested_state;
	}

	ImGui::SameLine();
	if (ImGui::Button("Reinit", button_size)) {
		slave->reinit();
	}
	ImGui::EndGroup();
	
	ImGui::SameLine();
	ImGui::BeginTable("FSM state", 2);
	TABLE_ENTRY("Link state", "%s", obj.lock()->link_up() ? "UP" : "DOWN");
	TABLE_ENTRY("AL status", "%s", ec_ALstatuscode2string(slave_info.ALstatuscode));
	TABLE_ENTRY("Curr. state", "%s", EC::ec_state_to_str(static_cast<ec_state>(slave_info.state)));
	TABLE_ENTRY("Req. state", "%s", EC::ec_state_to_str(requested_state));
	ImGui::EndTable();
}

void SidePanel::render() {
	const ImGuiViewport *viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowSize(ImVec2{ImGui::GetFontSize() * 30, viewport->WorkSize.y});
	ImGui::SetNextWindowPos(viewport->WorkPos);

	ImGui::Begin("Configuration", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | \
					ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

	render_main_menu();
	master_view->render();
	ImGui::Separator();
	slave_view_regs->render();
	ImGui::Separator();
	slave_view_state->render();
	ImGui::Separator();
	console.render();

	ImGui::End();

	coe_panel.render();
}
