#include <imgui.h>
#include <feedback/logger.hpp>

class Console {
public:
	Console() = default;
	~Console() = default;

	void render();
private:
	ImVec4 severity_to_color(Logger::Severity severity);
};
