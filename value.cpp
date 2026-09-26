// include/core/value.cpp
// Paper6 — 动态类型系统实现

#include "value.hpp"
#include <sstream>

namespace Paper6 {

// ===== 基础构造 =====
Value::Value() : typeName("null") {}

Value::Value(int v) : typeName("int"), intVal(v) {}

Value::Value(long long v) : typeName("int"), intVal(v) {}

Value::Value(double v) : typeName("double"), floatVal(v) {}

Value::Value(const std::string& v) : typeName("string"), stringVal(v) {}

Value::Value(const char* v) : typeName("string"), stringVal(v) {}

Value::Value(bool v) : typeName("bool"), boolVal(v) {}

Value::Value(const std::vector<Value>& v) : typeName("array"), arrayVal(v) {}

Value::Value(const std::map<std::string, Value>& v) : typeName("map"), mapVal(v) {}

// ===== 动态构造 =====
Value::Value(const std::string& type, const std::string& v)
    : typeName(type), stringVal(v) {}

Value Value::makeObject(const std::string& type) {
    Value v;
    v.typeName = type;
    return v;
}

Value Value::makeHandle(void* h) {
    Value v;
    v.typeName = "handle";
    v.handleVal = h;
    return v;
}

Value Value::makeFunction(const std::string& name) {
    Value v;
    v.typeName = "function";
    v.stringVal = name;
    return v;
}

Value Value::makeArray(const std::string& type, const std::vector<Value>& v) {
    Value r;
    r.typeName = type;
    r.arrayVal = v;
    return r;
}

Value Value::makeFont(const std::string& fontStr) {
    Value v = makeObject("font");
    size_t comma = fontStr.find(',');
    if (comma != std::string::npos) {
        std::string namePart = fontStr.substr(0, comma);
        size_t s = namePart.find_first_not_of(" \t");
        size_t e = namePart.find_last_not_of(" \t");
        v["name"] = (s != std::string::npos) ? namePart.substr(s, e - s + 1) : "";
        try { v["size"] = std::stoi(fontStr.substr(comma + 1)); }
        catch (...) { v["size"] = 0; }
    } else {
        v["name"] = fontStr;
        v["size"] = 14;  // 默认字号
    }
    return v;
}

// ===== 类型判断 =====
bool Value::is(const std::string& type) const { return typeName == type; }
bool Value::isNull() const { return typeName == "null"; }
bool Value::isInt() const { return typeName == "int"; }
bool Value::isFloat() const { return typeName == "double"; }
bool Value::isString() const { return typeName == "string"; }
bool Value::isBool() const { return typeName == "bool"; }
bool Value::isArray() const { return typeName == "array"; }
bool Value::isContainer() const { return typeName == "container" || typeName == "array"; }
bool Value::isMap() const { return typeName == "map"; }
bool Value::isHandle() const { return typeName == "handle"; }
bool Value::isColor() const { return typeName == "color"; }
bool Value::isFont() const { return typeName == "font"; }
bool Value::isFunction() const { return typeName == "function"; }

bool Value::isObject() const {
    // 非内建类型即为对象（用户自定义类等）
    static const char* base[] = {
        "null", "int", "double", "string", "bool",
        "array", "container", "map", "handle",
        "color", "font", "function"
    };
    for (auto b : base) if (typeName == b) return false;
    return true;
}

// ===== 标量转换 =====
int Value::asInt() const { return (int)intVal; }
double Value::asFloat() const { return floatVal; }
std::string Value::asString() const { return stringVal; }
bool Value::asBool() const { return boolVal; }
std::vector<Value> Value::asArray() const { return arrayVal; }
std::string Value::asColor() const { return stringVal; }
void* Value::asHandle() const { return handleVal; }

// ===== 成员访问 =====
Value& Value::operator[](const std::string& key) {
    return mapVal[key];
}

const Value& Value::operator[](const std::string& key) const {
    auto it = mapVal.find(key);
    if (it == mapVal.end()) throw std::runtime_error("key not found: " + key);
    return it->second;
}

Value& Value::operator[](size_t index) {
    return arrayVal[index];
}

bool Value::has(const std::string& key) const {
    return mapVal.find(key) != mapVal.end();
}

// ===== toString =====
std::string Value::toString() const {
    std::ostringstream oss;
    if (typeName == "null") return "null";
    if (typeName == "int") return std::to_string(intVal);
    if (typeName == "double") return std::to_string(floatVal);
    if (typeName == "string" || typeName == "color") return stringVal;
    if (typeName == "bool") return boolVal ? "true" : "false";
    if (typeName == "array" || typeName == "container") {
        oss << "[";
        for (size_t i = 0; i < arrayVal.size(); i++) {
            if (i) oss << ", ";
            oss << arrayVal[i].toString();
        }
        oss << "]";
        return oss.str();
    }
    if (typeName == "map" || isObject()) {
        oss << "{";
        bool first = true;
        for (const auto& kv : mapVal) {
            if (!first) oss << ", ";
            oss << kv.first << ": " << kv.second.toString();
            first = false;
        }
        oss << "}";
        return oss.str();
    }
    if (typeName == "handle") {
        oss << "[handle:0x" << std::hex << (uintptr_t)handleVal << "]";
        return oss.str();
    }
    if (typeName == "function") return "[function:" + stringVal + "]";
    return "[" + typeName + "]";
}

} // namespace Paper6
