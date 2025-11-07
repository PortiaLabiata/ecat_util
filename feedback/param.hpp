#pragma once
#include <string>
#include <list>
#include <iostream>

class AbstractParam {
public:
	AbstractParam(const std::string& _name) : name(_name) {
		instances.push_back(this);
	}

	virtual ~AbstractParam() {};

	enum class Type {
		Bool,
		Int,
		Float,
		String,
	};

	static void dump() {
		for (const auto& param : instances) {
			const void *value = param->_get();
			std::cout << param->name << "\t";
			switch (param->_type()) {
				case Type::Bool:
					std::cout << *reinterpret_cast<const bool*>(value) << std::endl;
					break;
				case Type::Int:
					std::cout << *reinterpret_cast<const int*>(value) << std::endl;
					break;
				case Type::Float:
					std::cout << *reinterpret_cast<const float*>(value) << std::endl;
					break;
				case Type::String:
					std::cout << *reinterpret_cast<const std::string*>(value) << std::endl;
					break;
				default:
					break;
			}
		}
	}

protected:
	virtual void _set(void *_value) = 0;
	virtual const void *_get() const = 0;
	virtual Type _type() const = 0;

	const std::string name;
	static std::list<AbstractParam*> instances;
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

using ParamBool 	= Param<bool, AbstractParam::Type::Bool>;
using ParamInt 		= Param<int, AbstractParam::Type::Int>;
using ParamFloat 	= Param<float, AbstractParam::Type::Float>;
using ParamString 	= Param<std::string, AbstractParam::Type::String>;
