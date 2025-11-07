#include "console.hpp"

#define COLOR_DEBUG ImVec4{1, 1, 1, 1};
#define COLOR_LOG ImVec4{1, 1, 1, 1}
#define COLOR_WARN ImVec4{1, 1, 0, 1}
#define COLOR_ERR ImVec4{1, 0, 0, 1}

ImVec4 Console::severity_to_color(Logger::Severity severity) {
	switch (severity) {
		case Logger::Severity::Debug:
			return COLOR_DEBUG;
		case Logger::Severity::Log:
			return COLOR_LOG;
		case Logger::Severity::Warning:
			return COLOR_WARN;
		case Logger::Severity::Error:
			return COLOR_ERR;
		default:
			return ImVec4{0, 0, 0, 1};
	}
}

void Console::render() {
	const auto* logger = Logger::get_singleton();	
	ImGui::BeginChild("Console");
	if (!logger) return;
	for (const auto& msg : logger->get_messages()) {
		auto color = severity_to_color(msg.severity);
		ImGui::TextColored(color, "%s", msg.message.c_str());
	}
	ImGui::EndChild();
}
