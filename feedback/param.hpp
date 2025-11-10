#pragma once
#include <list>
#include <mutex>
#include <imgui.h>

#define STR_BUFFER_SIZE 1024

class AbstractParam {
protected:
	AbstractParam() {
		render_flag = false;
	}

public:
	AbstractParam(const char *_name) : name(_name) {
		instances.push_back(this);
	}

	virtual ~AbstractParam() {};

	enum class Type {
		None,
		Bool,
		Int,
		Float,
		String,
	};

	void render();
	bool render_flag;

protected:
	virtual void _set(void *_value) = 0;
	virtual const void *_get() const = 0;
	virtual Type _type() const = 0;
	virtual void input_enter() = 0;

	const char *name;
	inline static std::list<AbstractParam*> instances;
};

template <typename T, AbstractParam::Type type>
class Param : public AbstractParam {
public:
	Param(const char *_name, T _default) : AbstractParam(_name), value(_default), input(_default) {}

	void set(T _value) {
		std::lock_guard<std::mutex> lock(mtx);
		value = _value;
	}

	const T& get() const {
		std::lock_guard<std::mutex> lock(mtx);
		return value;
	}

	void render() {
		if (reset_needed) {
			input_reset();
			reset_needed = false;
		}

		ImGui::TableNextColumn();
		ImGui::TextUnformatted(name);
		ImGui::TableNextColumn();
		_render();
		ImGui::TableNextColumn();
	}

private:
	void _render();
	void _set(void *_value) override {
		value = *reinterpret_cast<T*>(_value);
	}

	const void *_get() const override {
		return reinterpret_cast<const void*>(&value);
	}

	AbstractParam::Type _type() const override {
		return type;
	}

	void input_reset() { input = value; }
	// Duct tape, but will do
	void input_enter() override { set(input); }

	T value;
	T input;

	bool reset_needed = true;;
	mutable std::mutex mtx;
};

struct ParamSingletonError {};

class ParamManager : public AbstractParam {
public:
	ParamManager() : AbstractParam() {
		if (singleton != nullptr) {
			throw ParamSingletonError();	
		}
		singleton = this;
	}
	~ParamManager() = default;

	static ParamManager *get_singleton() { return singleton; }

private:
	static ParamManager *singleton;

	void _set(void *_val) override { (void)_val; }
	const void *_get() const override { return nullptr; } 
	AbstractParam::Type _type() const override { return Type::None; } 
	void input_enter() override {}
};

using ParamBool 	= Param<bool, AbstractParam::Type::Bool>;
using ParamInt 		= Param<int, AbstractParam::Type::Int>;
using ParamFloat 	= Param<float, AbstractParam::Type::Float>;
using ParamString 	= Param<char[STR_BUFFER_SIZE], AbstractParam::Type::String>;
