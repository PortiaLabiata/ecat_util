#pragma once
#include <memory>
#include <string>
#include <list>
#include <utility>
#include <imgui.h>
#include <soem/soem.h>
#include <ecat/view.hpp>
#include <feedback/param.hpp>

#include "console.hpp"
#include "coe_panel.hpp"

class MasterViewList : public MasterView {
public:
	void render();	
};

class SlaveViewRegisters : public SlaveView {
public:
	SlaveViewRegisters() : SlaveView() {
		set_object(slave_dummy);
	}
	void render();
};

class SlaveViewState : public SlaveView {
public:
	SlaveViewState() : SlaveView() {
		set_object(slave_dummy);
	}
	void render();
private:
	inline static ParamInt fsm_timeout{"State trans timeout", 20000};
	ec_state render_fsm_controls();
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
	ParamBool autoscan{"Scan on connect", true};

	void render_main_menu();
	void render_log();

	std::shared_ptr<ECATMaster> ecat_master = nullptr;

	std::unique_ptr<MasterViewList> master_view;
	std::shared_ptr<SlaveViewRegisters> slave_view_regs;
	std::shared_ptr<SlaveViewState> slave_view_state;

	IfaceList iface_list;	
	Console console;
	CoEPanel coe_panel;
};
