#include "param.hpp"

static ParamManager _singleton;
ParamManager *ParamManager::singleton;

void AbstractParam::render() {
	if (!render_flag) return;
	bool apply = false;
	ImGui::Begin("Parameters", &render_flag, ImGuiWindowFlags_AlwaysAutoResize);

	if (ImGui::Button("Apply")) {
		apply = true;
	}

	ImGui::BeginTable("Params", 3, ImGuiTableFlags_Sortable);

	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 20);
	ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);

	for (const auto param : instances) {
		ImGui::PushID(param);
		switch (param->_type()) {
			case AbstractParam::Type::Bool:
				static_cast<ParamBool*>(param)->render();
				break;
			case AbstractParam::Type::Int:
				static_cast<ParamInt*>(param)->render();
				break;
			case AbstractParam::Type::Float:
				static_cast<ParamFloat*>(param)->render();
				break;
			case AbstractParam::Type::String:
				static_cast<ParamString*>(param)->render();
				break;
			default:
				break;
		}
		if (apply) param->input_enter();
		ImGui::PopID();
	}
	ImGui::EndTable();
	ImGui::End();
}

template<>
void ParamBool::_render() {
	ImGui::Checkbox("", &input);
}

template<>
void ParamInt::_render() {
	ImGui::InputInt("", &input);	
}

template<>
void ParamFloat::_render() {
	ImGui::InputFloat("", &input);	
}

template<>
void ParamString::_render() {
	ImGui::InputText("", input, STR_BUFFER_SIZE);	
}

template<>
void ParamString::set(char _value[STR_BUFFER_SIZE]) {
	strncpy(value, _value, STR_BUFFER_SIZE - 1);
}

template<>
void ParamString::input_reset() {
	strncpy(input, value, STR_BUFFER_SIZE - 1);
}
