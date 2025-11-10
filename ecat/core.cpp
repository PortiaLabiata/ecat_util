#include <chrono>
#include <feedback/logger.hpp>
#include <cstring>
#include <mutex>
#include <thread>
#include "core.hpp"

std::shared_ptr<ECATSlave> slave_dummy = std::make_shared<ECATSlaveDummy>();

ECATMaster::ECATMaster(const char *iface_name) {
	if (ecx_init(&ctx, iface_name) <= 0) {
		Log::errstream() << "Couldn't init iface, execute as root";
		return;
	}
	iothread = std::thread(&ECATMaster::iothread_func, this);
	slave_iothread = std::thread(&ECATMaster::iothread_slave_func, this);
	//process_thread = std::thread(&ECATMaster::process_loop, this);
}

ECATMaster::~ECATMaster() {
	std::lock_guard<std::mutex> lock(master_context.mtx);
	master_context.stop = true;

	if (iothread.joinable()) {
		iothread.join();
	}
	if (slave_iothread.joinable()) {
		slave_iothread.join();	
	}
	ecx_close(&ctx);
	//process_thread.detach();
}

void ECATMaster::_scan_bus() {
	Log::logstream() << "Scanning bus...";
	if (ecx_config_init(&ctx) <= 0) {
		Log::errstream() << "Couldn't config any slaves";
		auto error_str = ecx_elist2string(&ctx);
		Log::errstream() << "SOEM error: " << (std::strcmp(error_str, "") != 0 ? error_str : "None");
	}
	group = &ctx.grouplist[0];
	auto bsize = ecx_config_map_group(&ctx, reinterpret_cast<void*>(iomap), 0);
	if (bsize > static_cast<int>(IOMAP_SIZE)) {
		Log::errstream() << "IOMap buffer overflown by " << bsize - IOMAP_SIZE << " bytes";
	}

	//slaves.clear();
	for (int i = 0; i < ctx.slavecount; i++) {
		slaves.emplace_back(std::make_shared<ECATSlave>(&ctx, i));		
		Log::logstream() << "Detected slave with configaddr=" << ctx.slavelist[i].configadr;
	}
}

void ECATMaster::_config_dc() {
	ecx_configdc(&ctx);
	expected_wkc = (group->outputsWKC * 2) + group->inputsWKC;
	Log::logstream() << "Expected WKC: " << expected_wkc;
}

void ECATMaster::_update_state() {
	if (ecx_readstate(&ctx) <= 0) {
		Log::errstream() << "Could not read state!";
	}
}

ECATSlave::ECATSlave(ecx_context *_ctx, size_t _index) : index(_index) {
	ctx = _ctx;	
}

bool ECATSlave::fsm_trans_valid(ec_state state) {
	bool status = false;
	switch (get_state()) {
		case EC_STATE_INIT:
			status = (state == EC_STATE_PRE_OP || state == EC_STATE_BOOT);
			break;
		case EC_STATE_PRE_OP:
			status = (state == EC_STATE_INIT || state == EC_STATE_SAFE_OP);
			break;
		case EC_STATE_SAFE_OP:
			status = (state == EC_STATE_OPERATIONAL || state == EC_STATE_PRE_OP);
			break;
		case EC_STATE_OPERATIONAL:
			status = (state == EC_STATE_SAFE_OP || state == EC_STATE_PRE_OP \
							|| state == EC_STATE_INIT);
			break;
		case EC_STATE_NONE:
		case EC_STATE_ACK:
		default:
			break;
	}
	return status;
}

// Returns last RECORDED slave state
ec_state ECATSlave::get_state() {
	return static_cast<ec_state>(ctx->slavelist[index].state);
}

void ECATMaster::iothread_func() {
	while (!master_context.stop) {
		std::unique_lock<std::mutex> locker(queue.mtx);
		is_inited = true; // Horrible and fragile
		queue.queue_evt.wait(locker);

		while (queue.size() > 0) {
			auto action = queue.pop();
			execute_action(action);
		}
	}
}

void ECATMaster::iothread_slave_func() {
	while (!master_context.stop) {
		std::unique_lock<std::mutex> locker(queue.mtx);
		ActionQueue<ECATSlave>::any_queue_evt.wait(locker); // FIXME: possibly add inited flag

		for (const auto& slave : slaves) {
			slave->exhaust_queue();	
		}
	}
}

void ECATMaster::process_loop() {
	while (1) {
		static auto prev_time = std::chrono::high_resolution_clock::now();
		auto now_time = std::chrono::high_resolution_clock::now();

		if (!(now_time - prev_time >= std::chrono::nanoseconds(cycle_time.get()))) {
			std::this_thread::yield();
		} else {
			prev_time = now_time;

			auto wkc = ecx_receive_processdata(&ctx, rx_timeout.get());
			if (expected_wkc & (wkc != expected_wkc)) {
			// One of slaves not responding or new slaves connected
				slaves_lost++;
			} else {
				slaves_lost = 0;
			}

			ecx_mbxhandler(&ctx, 0, 4);
			ecx_send_processdata(&ctx);
		}
	}
}

void ECATMaster::execute_action(ECATMaster::Action action) {
	switch (action) {
		case ECATMaster::Action::ConfigSlaves: {
			_scan_bus();	
			break;
		} // Action::ConfigSlaves
		case ECATMaster::Action::ConfigDC: {
			_config_dc();	
			break;
		} // Action::ConfigDC
		case ECATMaster::Action::UpdateState: {
			_update_state();	
			break;
		} // Action::UpdateState
		default:
			Log::errstream() << "Invalid action code " << static_cast<int>(action);
	}
}

void ECATSlave::exhaust_queue() {
	while (queue.size() > 0) {
		execute_action(queue.pop());	
	}
}

void ECATSlave::execute_action(ECATSlave::Action action) {
	switch (action) {
		case ECATSlave::Action::SetState:
			_set_state();
			break;
		case ECATSlave::Action::DownloadOD:
			_download_od();
			break;
		default:
			break;
	}
}

void ECATSlave::_set_state() {
	std::lock_guard<std::mutex> lock(slave_context.mtx);

	ctx->slavelist[index].state = slave_context.state;
	ecx_writestate(ctx, index);
	ecx_statecheck(ctx, index, slave_context.state, slave_context.timeout);
}

// TODO: DRY!!!!!!!!!
void ECATSlave::_download_od() {
	if (!ecx_readODlist(ctx, index, &od)) {
		Log::wrnstream() << "CoE OD not found for " << ctx->slavelist[index].configadr;
		return;
	}
	Log::logstream() << "CoE OD found for " << ctx->slavelist[index].configadr;
	for (size_t i = 0; i < od.Entries; i++) {
		ecx_readODdescription(ctx, i, &od);
	}
}

template<>
void ActionQueue<ECATSlave::Action>::push(ECATSlave::Action action) {
	{
		std::unique_lock<std::mutex> lock(mtx);
		queue.push(action);
	}
	any_queue_evt.notify_all();
}
