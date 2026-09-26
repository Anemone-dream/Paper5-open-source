// parameter/TypeSet.hpp
// Paper6 — 标准库类型定义

#ifndef PAPER6_TYPESET_HPP
#define PAPER6_TYPESET_HPP

#include <string>
#include <vector>
#include <unordered_set>

namespace Paper6 {

inline std::vector<std::string> standardTypes = {
    "value", "int", "double", "string", "bool",
    "array", "container", "map",
    "button", "text", "entry", "textarea",
    "checkbox", "radio",
    "combobox", "listbox",
    "slider", "progress", "panel", "group",
    "tab", "canvas", "picture", "menu",
    "timer", "window",
    "color", "font", "position", "size", "rect",
    "cursor", "icon"
};

inline std::unordered_set<std::string> standardTypeSet = {
    "value", "int", "double", "string", "bool",
    "array", "container", "map",
    "button", "text", "entry", "textarea",
    "checkbox", "radio",
    "combobox", "listbox",
    "slider", "progress", "panel", "group",
    "tab", "canvas", "picture", "menu",
    "timer", "window",
    "color", "font", "position", "size", "rect",
    "cursor", "icon"
};

inline bool isStandardType(const std::string& name) {
    return standardTypeSet.find(name) != standardTypeSet.end();
}

inline void addCustomType(const std::string& name) {
    standardTypeSet.insert(name);
    standardTypes.push_back(name);
}

} // namespace Paper6

#endif