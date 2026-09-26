// pslib/PslibBootloader.hpp
// Paper6 — PSLIB 引导加载器

#ifndef PAPER6_PSLIB_BOOTLOADER_HPP
#define PAPER6_PSLIB_BOOTLOADER_HPP

#include "../include/core/common.hpp"
#include "../include/core/value.hpp"
#include "../include/ast/ast.hpp"
#include <fstream>
#include <filesystem>
#include <set>

namespace fs = std::filesystem;

namespace Paper6 {

// ===== 函数条目 =====
struct FunctionEntry {
    string name;
    string returnType;
    vector<string> paramNames;
    vector<string> paramTypes;
    string body;
    bool isMacro = false;
    vector<string> dependencies;
};

// ===== 置换表 =====
class ReplacementTable {
private:
    map<string, vector<FunctionEntry>> table; // 函数名 -> 所有重载版本（按参数数量区分）

public:
    void add(const FunctionEntry& entry);
    const FunctionEntry* get(const string& name) const; // 返回任意一个（第一个存在的），用于存在性判断
    vector<const FunctionEntry*> getAll(const string& name) const; // 返回该名字下所有重载版本
    bool exists(const string& name) const;
    size_t size() const; // 返回总条目数
    void print() const;

    // 遍历所有已注册函数名
    template <typename Func>
    void forEachName(Func&& visitor) const {
        for (const auto& kv : table) {
            visitor(kv.first);
        }
    }
};

// ===== PSLIB 引导加载器 =====
class PslibBootloader {
private:
    ReplacementTable& table;
    set<string> loadedLibs;        // 已完全加载的库
    set<string> loadingStack;      // 正在加载中（用于检测循环引用）
    vector<string> searchPaths;

    string readFile(const string& path);
    string trim(const string& s);
    bool parseUsing(const string& content, size_t& pos, string& key, string& value);
    bool parseImport(const string& content, size_t& pos, string& importPath);
    bool parseFunction(const string& content, size_t& pos, FunctionEntry& entry);
    void parseFile(const string& path);
    string resolvePath(const string& baseDir, const string& path);
    void loadFile(const string& path);

public:
    PslibBootloader(ReplacementTable& t);
    void addSearchPath(const string& path);
    string findFile(const string& name);
    void load(const string& path);
    void loadNormal();
    void loadByName(const string& name);
    const ReplacementTable& getTable() const;
};

} // namespace Paper6

#endif