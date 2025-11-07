#include "view.hpp"

SlaveView::~SlaveView() {
	// We are more likely to delete instances from end to beginning, so this
	// should be faster
	for (auto iter = instances.rbegin(); iter != instances.rend(); iter++) {
		// Should not happen at all, but would prefer to leave it here
		// just in case things go south
		if (iter->expired()) continue;
		auto ptr = iter->lock();
		if (ptr.get() == this) {
			ptr.reset();
			instances.erase((iter++).base());
			break;
		}
	}
}

std::list<std::weak_ptr<SlaveView>> SlaveView::instances;

void MasterView::select_slave(size_t _index) {
	if (obj.expired()) return;
	const auto& slaves = obj.lock()->get_slaves();

	for (const auto& view : SlaveView::instances) {
		view.lock()->set_object(slaves[_index]);
	}
}
