#include <iostream>
#include <imgui.h>
#include "param.hpp"

static ParamManager _singleton;
ParamManager *ParamManager::singleton;

void AbstractParam::dump() {
	for (const auto& param : instances) {
		std::cout << param->name << "\t";
		switch (param->_type()) {
			case Type::Bool:
				std::cout << param->as_bool() << std::endl;
				break;
			case Type::Int:
				std::cout << param->as_int() << std::endl;
				break;
			case Type::Float:
				std::cout << param->as_float() << std::endl;
				break;
			case Type::String:
				std::cout << param->as_string() << std::endl;
				break;
			case Type::None:
			default:
				break;
		}
	}
}

void AbstractParam::render() {
	if (!render_flag) return;
	ImGui::Begin("Parameters", &render_flag, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::BeginTable("Params", 3, ImGuiTableFlags_Sortable);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 20);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
	for (const auto param : instances) {
		switch (param->_type()) {
			case AbstractParam::Type::Bool:
				param->render_bool();
				break;
			case AbstractParam::Type::Int:
				param->render_int();
				break;
			case AbstractParam::Type::Float:
				param->render_float();
				break;
			case AbstractParam::Type::String:
				param->render_string();
				break;
			default:
				break;
		}
	}
	ImGui::EndTable();
	ImGui::End();
}

void AbstractParam::render_bool() {
	static bool val = as_bool();
	ImGui::TableNextColumn();

	ImGui::PushID(&val);
	ImGui::Checkbox("", &val);
	ImGui::PopID();

	ImGui::TableNextColumn();
	ImGui::TextUnformatted(name.c_str());
	ImGui::TableNextColumn();

	if (ImGui::Button("Set")) {
		_set(static_cast<void*>(&val));
	}
}

void AbstractParam::render_int() {
	static int val = as_int();
	ImGui::TableNextColumn();

	ImGui::PushID(&val);
	ImGui::InputInt("", &val);
	ImGui::PopID();

	ImGui::TableNextColumn();
	ImGui::TextUnformatted(name.c_str());
	ImGui::TableNextColumn();

	if (ImGui::Button("Set")) {
		_set(static_cast<void*>(&val));
	}
}

void AbstractParam::render_float() {
	static float val = as_float();
	ImGui::TableNextColumn();

	ImGui::PushID(&val);
	ImGui::InputFloat("", &val);
	ImGui::PopID();

	ImGui::TableNextColumn();
	ImGui::TextUnformatted(name.c_str());
	ImGui::TableNextColumn();

	if (ImGui::Button("Set")) {
		_set(static_cast<void*>(&val));
	}
}

void AbstractParam::render_string() {
	static char val[1024];
	ImGui::TableNextColumn();

	ImGui::PushID(&val);
	ImGui::InputText(name.c_str(), val, 1024);
	ImGui::PopID();

	ImGui::TableNextColumn();
	ImGui::TextUnformatted(name.c_str());
	ImGui::TableNextColumn();

	if (ImGui::Button("Set")) {
		_set(static_cast<void*>(val));
	}
}
