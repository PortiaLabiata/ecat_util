#pragma once
#include <memory>
#include <string>
#include <list>
#include <utility>
#include <imgui.h>
#include <soem/soem.h>
#include <ecat/view.hpp>

class MasterViewList : public MasterView {
public:
	void render();		
};

class SlaveViewRegisters : public SlaveView {
public:
	void render();
};

class IfaceList {
public:
	IfaceList() = default;
	~IfaceList() = default;

	auto begin() {
		return adapters.begin();
	}
	auto end() {
		return adapters.end();
	}

	void scan();
private:
	std::list<std::pair<std::string, bool>> adapters;
};

class SidePanel {
public:
	SidePanel();
	~SidePanel() = default;

	SidePanel(const SidePanel& other) = delete;
	SidePanel& operator=(const SidePanel& other) = delete;

	void render();
private:
	void render_main_menu();
	void render_log();

	std::unique_ptr<MasterViewList> master_view;
	std::shared_ptr<SlaveViewRegisters> slave_view_regs;
	IfaceList iface_list;	

	std::shared_ptr<ECATMaster> ecat_master = nullptr;
};
