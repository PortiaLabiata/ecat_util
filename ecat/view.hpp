#pragma once
#include <memory>
#include <list>
#include "core.hpp"

template <typename T>
class View {
public:
	View(std::shared_ptr<T> _obj) : obj(_obj) {}
	~View() = default;

	void set_object(std::shared_ptr<T> _obj) {
		obj = _obj;
	}

protected:
	std::weak_ptr<T> obj;	
};

class SlaveView : public View<ECATSlave> {
	friend class MasterView;
protected:
	SlaveView(std::shared_ptr<ECATSlave> _obj) : View(_obj) {}
	SlaveView() : View(nullptr) {};
public:
	template <typename T>
	static std::shared_ptr<T> construct() {
		auto ptr = std::make_shared<T>();
		instances.push_back(ptr);
		return ptr;
	}

	template <typename T>
	static std::shared_ptr<T> construct(std::shared_ptr<ECATSlave> _obj) {
		auto ptr = std::make_shared<T>(_obj);
		instances.push_back(ptr);
		return ptr;
	}

	~SlaveView();
private:
	// I tried factory method with auto-registering before,
	// but this makes for much simpler structure, since there is only
	// one bus and slave list anyway
	static std::list<std::weak_ptr<SlaveView>> instances;
};

class MasterView : public View<ECATMaster> {
public:
	MasterView(std::shared_ptr<ECATMaster> _obj) : View(_obj) {}	
	MasterView() : View(nullptr) {}
	~MasterView() = default;

	void select_slave(size_t _index);
};
