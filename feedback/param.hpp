#pragma once
#include <string>
#include <list>

class AbstractParam {
protected:
	AbstractParam() {
		render_flag = false;
	}

public:
	AbstractParam(const std::string& _name) : name(_name) {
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

	static void dump();	
	void render();
	void set_render_flag(bool _val) { render_flag = _val; }

protected:
	virtual void _set(void *_value) = 0;
	virtual const void *_get() const = 0;
	virtual Type _type() const = 0;

	void render_bool();
	void render_int();
	void render_float();
	void render_string();

	bool as_bool() {
		return *reinterpret_cast<const bool*>(_get());
	}

	int as_int() {
		return *reinterpret_cast<const int*>(_get());
	}

	float as_float() {
		return *reinterpret_cast<const float*>(_get());
	}

	const std::string& as_string() {
		return *reinterpret_cast<const std::string*>(_get());
	}

	const std::string name;
	inline static std::list<AbstractParam*> instances;
	bool render_flag;
};

template <typename T, AbstractParam::Type type>
class Param : public AbstractParam {
public:
	Param(const std::string& _name, T _default) : AbstractParam(_name), value(_default) {}

	void set(T& _value) {
		value = _value;
	}

	const T& get() const {
		return value;
	}
private:
	void _set(void *_value) override {
		value = *reinterpret_cast<T*>(_value);
	}

	const void *_get() const override {
		return reinterpret_cast<const void*>(&value);
	}

	AbstractParam::Type _type() const override {
		return type;
	}

	T value;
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
};

using ParamBool 	= Param<bool, AbstractParam::Type::Bool>;
using ParamInt 		= Param<int, AbstractParam::Type::Int>;
using ParamFloat 	= Param<float, AbstractParam::Type::Float>;
using ParamString 	= Param<std::string, AbstractParam::Type::String>;
