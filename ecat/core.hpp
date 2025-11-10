#pragma once
#include "ecat/util.hpp"
#include "feedback/logger.hpp"
#include <condition_variable>
#include <memory>
#include <queue>
#include <thread>
#include <inttypes.h>
#include <vector>
#include <cstdio>
#include <soem/soem.h>

#include <feedback/param.hpp>

#define IOMAP_SIZE 4096

template <typename T>
struct ActionQueue {
	std::mutex mtx;
	std::queue<T> queue;

	void push(T action) {
		{
			std::unique_lock<std::mutex> lock(mtx);
			queue.push(action);
		}
		queue_evt.notify_all();
	}

	T pop() {
		auto temp = queue.front();
		queue.pop();
		return temp;
	}

	size_t size() {
		return queue.size();
	}

	std::condition_variable queue_evt;
	static std::condition_variable any_queue_evt;
};

struct ContextAbstract {
	std::mutex mtx;
};

class ECATSlave {
	friend class ECATMaster;
public:
	ECATSlave(ecx_context *ctx, size_t index);
	~ECATSlave() = default;

	const ec_slavet &get_slaveinfo() const {
		return ctx->slavelist[index];
	}

	void set_state(ec_state state, unsigned int timeout_ms) {
		if (!fsm_trans_valid(state)) {
			Log::wrnstream() << "Illegal state transition from " << EC::ec_state_to_str(get_state()) \
					<< " to " << EC::ec_state_to_str(state);
			if (!allow_inv_trans.get()) return;
		}
		slave_context.state = state;	
		slave_context.timeout = timeout_ms;
		queue.push(Action::SetState);
	}

	void download_od() { queue.push(Action::DownloadOD); }
	void reinit() { queue.push(Action::Reinit); }

	ec_state get_state();
	const ec_ODlistt& get_od() const { return od; }
	bool link_up() { return !get_slaveinfo().islost; }; 

private:
	inline static ParamBool allow_inv_trans{"Allow invalid transitions", false};
	inline static ParamInt reinit_timeout{"Reinit timeout", 500};

	void _set_state();
	void _download_od();
	void _reinit() { ecx_reconfig_slave(ctx, index, reinit_timeout.get()); }

	enum class Action {
		SetState,
		DownloadOD,
		Reinit
	};

	struct Context {
		std::mutex mtx;
		ec_state state;
		unsigned int timeout;
	};

	Context slave_context;
	ActionQueue<Action> queue;

	void execute_action(Action action);
	void exhaust_queue();

	bool fsm_trans_valid(ec_state new_state);


	// I hate it, but should work, since ctx is not supposed to be null
	// until the execution stops
	ecx_context *ctx;
	const size_t index;
	ec_ODlistt od;
};
using ECATSlavePtr = std::shared_ptr<ECATSlave>;

class ECATSlaveDummy : public ECATSlave {
public:
	ECATSlaveDummy() : ECATSlave(&mock_ctx, 0) {}
private:
	ecx_context mock_ctx;
};

class ECATMaster {
public:
	ECATMaster(const char *iface_name);
	~ECATMaster();

	void scan_bus() { queue.push(Action::ConfigSlaves); }
	void update_state() { queue.push(Action::UpdateState); }
	void config_dc() { queue.push(Action::ConfigDC); }

	const std::vector<ECATSlavePtr>& get_slaves() const {
		return slaves;
	}

	int get_expected_wc() const { return expected_wkc; }
	bool inited() const { return is_inited; }

private:
	inline static ParamInt cycle_time{"Cyclic task period, ns", 1000};
	inline static ParamInt rx_timeout{"RX processdata timeout", 1000};

	void _scan_bus();
	void _update_state();
	void _config_dc();

	enum class Action {
		ConfigSlaves,
		UpdateState,
		ConfigDC,
	};

	void execute_action(Action action);

	// Stub
	struct Context {
		std::mutex mtx;
		std::atomic_bool stop{false};
	};

	void iothread_func();
	void iothread_slave_func();
	void process_loop();

	std::thread iothread;
	std::thread slave_iothread;
	std::thread process_thread;

	Context master_context;
	ActionQueue<Action> queue;
	bool is_inited = false;

	std::vector<std::shared_ptr<ECATSlave>> slaves;

	ecx_context ctx;
	ec_groupt *group;
	uint8 iomap[IOMAP_SIZE];
	int expected_wkc;
	int slaves_lost;
};
using ECATMasterPtr = std::shared_ptr<ECATMaster>;

struct BusReadError {
	const char *circumstances;
};

template <typename T>
std::condition_variable ActionQueue<T>::any_queue_evt;

extern std::shared_ptr<ECATSlave> slave_dummy;
