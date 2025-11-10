#include <soem/soem.h>
#include <ecat/core.hpp>
#include <ecat/view.hpp>

class ODSlaveView : public SlaveView {
public:
	void render();
};

class CoEPanel {
public:
	CoEPanel();
	~CoEPanel() = default;

	void render();

	bool render_flag = false;
private:
	std::shared_ptr<ODSlaveView> od_slave_view;
};
