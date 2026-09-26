// pslib/PslibBootloader.cpp
// Paper6 — PSLIB 引导加载器实现

#include "PslibBootloader.hpp"
#include <cstdio>

namespace Paper6 {

// ===== ReplacementTable =====
void ReplacementTable::add(const FunctionEntry& entry) {
    table[entry.name].push_back(entry);
}

const FunctionEntry* ReplacementTable::get(const string& name) const {
    auto it = table.find(name);
    if (it != table.end() && !it->second.empty()) return &it->second.front();
    return nullptr;
}

vector<const FunctionEntry*> ReplacementTable::getAll(const string& name) const {
    vector<const FunctionEntry*> result;
    auto it = table.find(name);
    if (it != table.end()) {
        result.reserve(it->second.size());
        for (const auto& e : it->second) result.push_back(&e);
    }
    return result;
}

bool ReplacementTable::exists(const string& name) const {
    auto it = table.find(name);
    return it != table.end() && !it->second.empty();
}

size_t ReplacementTable::size() const {
    size_t total = 0;
    for (const auto& [name, entries] : table) total += entries.size();
    return total;
}

void ReplacementTable::print() const {
    printf("ReplacementTable (%zu functions):\n", size());
    for (const auto& [name, entries] : table) {
        for (const auto& entry : entries) {
            printf("  %s(", name.c_str());
            for (size_t i = 0; i < entry.paramNames.size(); i++) {
                if (i > 0) printf(", ");
                printf("%s", entry.paramNames[i].c_str());
            }
            printf(") -> %s\n", entry.returnType.c_str());
        }
    }
}

// ===== PslibBootloader =====
PslibBootloader::PslibBootloader(ReplacementTable& t) : table(t) {
    searchPaths = {
        "./pslib/",
        "./Lib/",
        "../pslib/",
        "../Lib/",
        "./"
    };
}

void PslibBootloader::addSearchPath(const string& path) {
    searchPaths.push_back(path);
}

string PslibBootloader::readFile(const string& path) {
    ifstream file(path);
    if (!file.is_open()) return "";
    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    return content;
}

string PslibBootloader::trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\n\r");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\n\r");
    return s.substr(start, end - start + 1);
}

bool PslibBootloader::parseUsing(const string& content, size_t& pos, string& key, string& value) {
    size_t usingPos = content.find("using", pos);
    if (usingPos == string::npos || usingPos != pos) return false;

    size_t keyStart = usingPos + 5;
    while (keyStart < content.size() && isspace(content[keyStart])) keyStart++;

    size_t keyEnd = keyStart;
    while (keyEnd < content.size() && (isalnum(content[keyEnd]) || content[keyEnd] == '_')) keyEnd++;

    if (keyStart == keyEnd) { pos = usingPos + 5; return false; }

    string k = content.substr(keyStart, keyEnd - keyStart);

    size_t valStart = content.find("\"", keyEnd);
    if (valStart == string::npos) { pos = keyEnd + 1; return false; }

    size_t valEnd = content.find("\"", valStart + 1);
    if (valEnd == string::npos) { pos = valStart + 1; return false; }

    string v = content.substr(valStart + 1, valEnd - valStart - 1);

    size_t semicolon = content.find(";", valEnd);
    if (semicolon != string::npos && semicolon < content.size()) {
        pos = semicolon + 1;
    } else {
        pos = valEnd + 1;
    }

    key = k;
    value = v;
    return true;
}

bool PslibBootloader::parseImport(const string& content, size_t& pos, string& importPath) {
    size_t importPos = content.find("import", pos);
    if (importPos == string::npos || importPos != pos) return false;

    size_t quoteStart = content.find("\"", importPos);
    if (quoteStart == string::npos) { pos = importPos + 6; return false; }

    size_t quoteEnd = content.find("\"", quoteStart + 1);
    if (quoteEnd == string::npos) { pos = quoteStart + 1; return false; }

    importPath = content.substr(quoteStart + 1, quoteEnd - quoteStart - 1);
    pos = quoteEnd + 1;
    return true;
}
bool PslibBootloader::parseFunction(const string& content, size_t& pos, FunctionEntry& entry) {
    // 跳过空白
    while (pos < content.size() && isspace(content[pos])) pos++;
    if (pos >= content.size()) return false;

    size_t savedPos = pos;

    // 1. 提取返回类型 (value, int, string, bool 等)
    size_t typeStart = pos;
    while (typeStart < content.size() && isspace(content[typeStart])) typeStart++;
    size_t typeEnd = typeStart;
    while (typeEnd < content.size() && (isalpha(content[typeEnd]) || content[typeEnd] == '_')) typeEnd++;
    if (typeStart == typeEnd) {
        pos = savedPos + 1;
        return false;
    }
    string returnType = content.substr(typeStart, typeEnd - typeStart);

    // 只支持 value 类型（后续可扩展）
    if (returnType != "value" && returnType != "int" && returnType != "string" && returnType != "bool") {
        pos = typeEnd + 1;
        return false;
    }

    // 2. 提取函数名
    size_t nameStart = typeEnd;
    while (nameStart < content.size() && isspace(content[nameStart])) nameStart++;
    size_t nameEnd = nameStart;
    while (nameEnd < content.size() && (isalnum(content[nameEnd]) || content[nameEnd] == '_')) nameEnd++;
    if (nameStart == nameEnd) {
        pos = typeEnd + 1;
        return false;
    }
    string funcName = content.substr(nameStart, nameEnd - nameStart);

    // 3. 提取参数列表 ( ... )
    size_t paramStart = content.find("(", nameEnd);
    if (paramStart == string::npos) {
        pos = nameEnd + 1;
        return false;
    }

    size_t paramEnd = content.find(")", paramStart);
    if (paramEnd == string::npos) {
        pos = paramStart + 1;
        return false;
    }

    string paramStr = content.substr(paramStart + 1, paramEnd - paramStart - 1);
    vector<string> paramNames, paramTypes;

    if (!trim(paramStr).empty()) {
        string p = trim(paramStr);
        size_t commaPos = p.find(",");
        while (commaPos != string::npos) {
            string param = trim(p.substr(0, commaPos));
            if (!param.empty()) {
                paramNames.push_back(param);
                paramTypes.push_back("value");
            }
            p = p.substr(commaPos + 1);
            commaPos = p.find(",");
        }
        if (!trim(p).empty()) {
            string param = trim(p);
            paramNames.push_back(param);
            paramTypes.push_back("value");
        }
    }

    // 4. 提取函数体 { ... }
    size_t bodyStart = content.find("{", paramEnd);
    if (bodyStart == string::npos) {
        pos = paramEnd + 1;
        return false;
    }

    int braceCount = 0;
    size_t bodyEnd = bodyStart;
    for (size_t i = bodyStart; i < content.size(); i++) {
        if (content[i] == '{') braceCount++;
        else if (content[i] == '}') {
            braceCount--;
            if (braceCount == 0) {
                bodyEnd = i;
                break;
            }
        }
    }
    if (braceCount != 0) {
        pos = bodyStart + 1;
        return false;
    }

    string body = trim(content.substr(bodyStart + 1, bodyEnd - bodyStart - 1));

    // 5. 填充 entry
    entry.name = funcName;
    entry.returnType = returnType;
    entry.paramNames = paramNames;
    entry.paramTypes = paramTypes;
    entry.body = body;
    entry.isMacro = false;

    pos = bodyEnd + 1;
    return true;
}

void PslibBootloader::parseFile(const string& path) {
    string content = readFile(path);
    if (content.empty()) {
        printf("Warning: Cannot read %s\n", path.c_str());
        return;
    }

    size_t pos = 0;
    while (pos < content.size()) {
        while (pos < content.size() && isspace(content[pos])) pos++;
        if (pos >= content.size()) break;

        string key, value;
        size_t savedPos = pos;
        if (parseUsing(content, pos, key, value)) {
            // using 指令在当前阶段不需要处理
            continue;
        }

        string importPath;
        pos = savedPos;
        if (parseImport(content, pos, importPath)) {
            string parentDir = fs::path(path).parent_path().string();
            string fullPath = resolvePath(parentDir, importPath);
            if (fs::exists(fullPath)) {
                loadFile(fullPath);
            } else {
                printf("Warning: import not found: %s (from %s)\n", importPath.c_str(), path.c_str());
            }
            continue;
        }

        FunctionEntry entry;
        pos = savedPos;
        if (parseFunction(content, pos, entry)) {
            if (!entry.name.empty()) {
                table.add(entry);
                printf("  function: %s\n", entry.name.c_str());
            }
            continue;
        }

        pos++;
    }
}

string PslibBootloader::resolvePath(const string& baseDir, const string& path) {
    if (path.empty()) return "";
    if (fs::path(path).is_absolute()) {
        return path;
    }
    string fullPath = baseDir + "/" + path;
    fs::path p(fullPath);
    return p.lexically_normal().string();
}

void PslibBootloader::loadFile(const string& path) {
    string absPath = fs::absolute(path).string();

    if (loadingStack.count(absPath)) {
        printf("Error: Circular import detected: %s\n", absPath.c_str());
        return;
    }

    if (loadedLibs.count(absPath)) {
        return; // 已加载，直接跳过
    }

    loadingStack.insert(absPath);

    printf("Loading: %s\n", path.c_str());

    parseFile(absPath);

    loadingStack.erase(absPath);
    loadedLibs.insert(absPath);
}

string PslibBootloader::findFile(const string& name) {
    for (const auto& dir : searchPaths) {
        string fullPath = dir + name;
        if (fs::exists(fullPath)) {
            return fullPath;
        }
        if (name.find(".pslib") == string::npos) {
            string withExt = dir + name + ".pslib";
            if (fs::exists(withExt)) {
                return withExt;
            }
        }
    }
    return "";
}

void PslibBootloader::load(const string& path) {
    if (!fs::exists(path)) {
        printf("Error: File not found %s\n", path.c_str());
        return;
    }
    loadFile(path);
}

void PslibBootloader::loadNormal() {
    vector<string> names = {"normal.pslib", "normal"};
    for (const auto& name : names) {
        string path = findFile(name);
        if (!path.empty()) {
            load(path);
            return;
        }
    }
    printf("Warning: normal.pslib not found\n");
}

void PslibBootloader::loadByName(const string& name) {
    string path = findFile(name);
    if (!path.empty()) {
        load(path);
        return;
    }
    printf("Warning: %s.pslib not found\n", name.c_str());
}

const ReplacementTable& PslibBootloader::getTable() const {
    return table;
}

} // namespace Paper6