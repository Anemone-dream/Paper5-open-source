// include/core/value.hpp
// Paper6 — 动态类型系统
//
// 设计理念（Paper6 格言：最简单的动态）：
//   - 类型由 typeName 字符串标识，不硬编码 enum
//   - 用户自定义类型（class Student 等）无需修改 Value 即可使用
//   - 复合类型统一用 mapVal / arrayVal 存储，成员访问走 operator[]
//   - 内建标量类型提供便捷 isXxx / asXxx，但都基于 typeName 判断

#ifndef PAPER6_VALUE_HPP
#define PAPER6_VALUE_HPP

#include <string>
#include <vector>
#include <map>
#include <stdexcept>

namespace Paper6
{

    struct Value
    {
        // ===== 动态类型名 =====
        // 内建: "null" / "int" / "double" / "string" / "bool"
        //       "array" / "container" / "map" / "handle"
        //       "color" / "function"
        // 用户自定义: 任意类名 (如 "Student")，数据存 mapVal
        std::string typeName = "null";

        // ===== 统一存储（按 typeName 决定含义）=====
        long long intVal = 0;                // int
        double floatVal = 0.0;               // double
        std::string stringVal;               // string / color / function-name
        bool boolVal = false;                // bool
        std::vector<Value> arrayVal;         // array / container
        std::map<std::string, Value> mapVal; // map / object / font / position / ... 任意复合
        void *handleVal = nullptr;           // handle (Win32 HWND/HMENU 等)

        // ===== 基础构造（内建类型）=====
        Value();                                      // null
        Value(int v);                                 // int
        Value(long long v);                           // int
        Value(double v);                              // double
        Value(const std::string &v);                  // string
        Value(const char *v);                         // string
        Value(bool v);                                // bool
        Value(const std::vector<Value> &v);           // array
        Value(const std::map<std::string, Value> &v); // map

        // ===== 动态构造 =====
        // 指定类型名 + 字符串值（如 color: Value("color", "#FF0000")）
        Value(const std::string &type, const std::string &v);
        // 空对象（自定义类型，成员存 mapVal）
        static Value makeObject(const std::string &type);
        // 句柄
        static Value makeHandle(void *h);
        // 函数引用
        static Value makeFunction(const std::string &name);
        // 指定类型的数组
        static Value makeArray(const std::string &type, const std::vector<Value> &v);
        // 字体（解析 "name, size" 存入 mapVal 的 name/size 键）
        static Value makeFont(const std::string &fontStr);

        // ===== 类型判断（基于 typeName 字符串）=====
        bool is(const std::string &type) const;
        bool isNull() const;
        bool isInt() const;
        bool isFloat() const;
        bool isString() const;
        bool isBool() const;
        bool isArray() const;
        bool isContainer() const;
        bool isMap() const;
        bool isHandle() const;
        bool isColor() const;
        bool isFont() const;
        bool isFunction() const;
        bool isObject() const; // 任意非内建类型（用户自定义类等）

        // ===== 标量转换（内建类型便捷方法）=====
        int asInt() const;
        double asFloat() const;
        std::string asString() const; // stringVal
        bool asBool() const;
        std::vector<Value> asArray() const;
        std::string asColor() const; // stringVal
        void *asHandle() const;

        // ===== 通用成员访问（动态，object/map/font 等通用）=====
        Value &operator[](const std::string &key);             // mapVal（不存在则创建 null）
        const Value &operator[](const std::string &key) const; // mapVal（不存在抛异常）
        Value &operator[](size_t index);                       // arrayVal
        bool has(const std::string &key) const;

        const std::string &getTypeName() const { return typeName; }
        void setTypeName(const std::string &t) { typeName = t; }

        std::string toString() const;
    };

} // namespace Paper6

#endif
