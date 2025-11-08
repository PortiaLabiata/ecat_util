#include <soem/soem.h>
#include <ecat/core.hpp>

class CoEPanel {
public:
	CoEPanel() = default;
	~CoEPanel() = default;

	void render();

	bool render_flag = false;
};
