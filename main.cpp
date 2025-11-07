#include <memory>
#include <feedback/logger.hpp>
#include "window.hpp"
#include <feedback/param.hpp>

int main(int argc, char **argv) {
	(void)argc;
	(void)argv;

	Log::logstream() << "Starting application";
	auto window = std::make_unique<Window>(ImVec2{600, 600}, "EtherCAT Utility");
	AbstractParam::dump();

	while (!window->should_exit()) {
		window->loop();
	}
	return 0;
}
