#pragma once
#include <memory>
#include <imgui.h>
#include <GLFW/glfw3.h>

#include "side_panel.hpp"

class Window {
public:
	Window(ImVec2 dims, const char *title);
	~Window();

	void loop();
	bool should_exit() { return glfwWindowShouldClose(window); }

private:
	const ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
	GLFWwindow *window;

	/* Render instances */
	std::unique_ptr<SidePanel> side_panel;
};
