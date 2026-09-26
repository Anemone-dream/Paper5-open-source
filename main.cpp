// src/main.cpp
// Paper6 编译器 — 入口
// 完整编译管线：读取源文件 → 词法分析 → 语法分析 → 加载 pslib → 代码生成 → C++ 编译 → 清理

#include "../include/core/common.hpp"
#include "../include/core/token.hpp"
#include "../include/core/value.hpp"
#include "../include/ast/ast.hpp"
#include "../include/lexer/lexer.hpp"
#include "../include/parser/parser.hpp"
#include "../include/codegen/codegen_build.hpp"
#include "../pslib/PslibBootloader.hpp"
#include "../parameter/TypeSet.hpp"

#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <vector>
#include <windows.h>
#include <filesystem>

namespace fs = std::filesystem;

using namespace Paper6;

// ===== 工具函数 =====

// 打印帮助信息
void printUsage()
{
    printf("Paper6 Compiler v%s\n", PAPER6_VERSION);
    printf("Usage: paper6c <source.paper> [options...]\n");
    printf("Options:\n");
    printf("  --normal       Load all standard libraries at once (equivalent to --string --array --io --math --win32)\n");
    printf("  --<libname>    Load pslib/<libname>.pslib individually (repeatable, e.g. --math --debug)\n");
    printf("  --debug        Generate debug info in the output C++ code (breakpoints, logging)\n");
    printf("  --keep-cpp     Keep generated C++ intermediate files after compilation\n");
    printf("  --help         Show this help message\n");
}

// 获取编译器所在目录（用于定位 tools 工具链）
static fs::path getCompilerDir()
{
    // 读取自身 exe 路径，取其目录
    char pathBuf[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(NULL, pathBuf, MAX_PATH);
    if (len == 0 || len == MAX_PATH)
    {
        // 回退：假设在当前目录下
        return fs::current_path();
    }
    return fs::path(pathBuf).parent_path();
}

// 规范化 import 语句中的库名：去掉 .pslib 后缀、basename 部分
static std::string normalizeLibName(const std::string &raw)
{
    std::string s = raw;
    if (s.size() >= 6 && s.compare(s.size() - 6, 6, ".pslib") == 0)
        s.erase(s.size() - 6);
    size_t slash = s.find_last_of("/\\");
    if (slash != std::string::npos)
        s = s.substr(slash + 1);
    return s;
}

// 从 argv 中解析命令行参数
struct CompileArgs
{
    std::string sourceFile;
    bool loadNormal = false;
    bool debugMode = false;
    bool keepCpp = false;
    std::vector<std::string> extraLibs; // --<libname> 列表（除 --normal 外）
};

// 已知选项和库名（用于参数验证）
static const char* KNOWN_OPTIONS[] = {"normal", "debug", "keep-cpp", "help"};
static const char* KNOWN_LIBS[] = {
    "normal", "math", "math2", "string", "text", "array", "container",
    "list", "tree", "dict", "set", "queue", "stack", "io", "file",
    "win32", "color", "time",
    "json", "regex", "crypto", "http", "system", "numeric", "log"
};

static bool isKnownFlag(const std::string &flag)
{
    for (auto v : KNOWN_OPTIONS)
        if (flag == v) return true;
    return false;
}

static bool isKnownLib(const std::string &lib)
{
    for (auto v : KNOWN_LIBS)
        if (lib == v) return true;
    return false;
}

static CompileArgs parseArgs(int argc, char *argv[])
{
    CompileArgs args;

    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];
        if (arg == "--normal")
            args.loadNormal = true;
        else if (arg == "--debug")
            args.debugMode = true;
        else if (arg == "--keep-cpp")
            args.keepCpp = true;
        else if (arg == "--help")
        {
            printUsage();
            exit(0);
        }
        else if (arg.rfind("--", 0) == 0)
        {
            std::string flag = arg.substr(2);
            if (isKnownFlag(flag))
                continue; // 已在上面处理过
            if (!isKnownLib(flag))
            {
                printf("Error: Unknown argument '%s'\n", arg.c_str());
                printUsage();
                exit(1);
            }
            args.extraLibs.push_back(flag);
        }
        else if (args.sourceFile.empty())
        {
            args.sourceFile = arg;
        }
        else
        {
            printf("Error: Unknown argument '%s'\n", arg.c_str());
            printUsage();
            exit(1);
        }
    }
    return args;
}

// ===== 主函数 =====

int main(int argc, char *argv[])
{
    printf("=== Paper6 Compiler v%s ===\n", PAPER6_VERSION);
    fflush(stdout);

    // ---- 1/7 解析命令行参数 ----
    CompileArgs ca = parseArgs(argc, argv);
    if (ca.sourceFile.empty())
    {
        printf("Error: No source file specified.\n");
        printUsage();
        return 1;
    }

    // ---- 2/7 读取源文件 ----
    printf("[1/7] Reading source file: %s\n", ca.sourceFile.c_str());
    std::ifstream file(ca.sourceFile);
    if (!file.is_open())
    {
        printf("Error: Cannot open '%s'\n", ca.sourceFile.c_str());
        return 1;
    }
    std::string source((std::istreambuf_iterator<char>(file)),
                       std::istreambuf_iterator<char>());
    file.close();
    printf("  Size: %zu bytes\n", source.size());

    // ---- 3/7 词法分析 ----
    printf("[2/7] Lexing...\n");
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    printf("  Tokens: %zu\n", tokens.size());

    // ---- 4. 语法分析 ----
    printf("[3/6] Parsing...\n");
    Parser parser(tokens);
    auto ast = parser.parse();
    if (!ast)
    {
        printf("Error: Parse failed — AST is null.\n");
        return 1;
    }
    printf("  AST OK\n");

    // ---- 5/7 加载 pslib ----
    printf("[4/7] Loading libraries...\n");
    ReplacementTable replacementTable;
    PslibBootloader bootloader(replacementTable);

    bool anyPslibLoaded = false;
    bool normalLoaded = false;

    auto loadOneLib = [&](const std::string &libName) -> bool
    {
        if (libName == "normal")
        {
            if (normalLoaded)
                return true;
            try
            {
                bootloader.loadNormal();
                normalLoaded = true;
                anyPslibLoaded = true;
                printf("  -> normal (standard set) ... OK\n");
                return true;
            }
            catch (const std::exception &e)
            {
                printf("  -> normal ... FAIL: %s\n", e.what());
                return false;
            }
        }
        printf("  -> pslib/%s.pslib ... ", libName.c_str());
        fflush(stdout);
        try
        {
            bootloader.loadByName(libName);
            anyPslibLoaded = true;
            printf("OK\n");
            return true;
        }
        catch (const std::exception &e)
        {
            printf("FAIL: %s\n", e.what());
            return false;
        }
    };

    if (!ca.loadNormal && ca.extraLibs.empty() && ast->imports.empty())
    {
        printf("  (no libraries to load)\n");
    }
    else
    {
        // ① 文件内 import 语句优先加载
        for (const auto &imp : ast->imports)
            loadOneLib(normalizeLibName(imp));
        // ② --normal 命令行
        if (ca.loadNormal)
            loadOneLib("normal");
        // ③ --<libname> 命令行（最后加载，可覆盖/扩展）
        for (const auto &libName : ca.extraLibs)
            loadOneLib(libName);
        replacementTable.print();
    }
    printf("\n");

    // ---- 6/7 代码生成 ----
    printf("[5/7] Generating C++ code...\n");
    printf("  debugMode = %s\n", ca.debugMode ? "true" : "false");
    fs::path sourcePath = fs::absolute(ca.sourceFile);
    fs::path sourceDir = sourcePath.parent_path();
    fs::path genDir = sourceDir / "code_generation";
    fs::create_directories(genDir);

    fs::path cppFile = genDir / "main.cpp";
    fs::path hppFile = genDir / "import.hpp";

    std::stringstream output;
    std::stringstream imports;
    int indentLevel = 0;

    CodeGenerator generator(replacementTable, output, imports, indentLevel);
    try {
        generator.generate(*ast, cppFile.string(), hppFile.string(), ca.debugMode, anyPslibLoaded);
    } catch (const std::exception &e) {
        printf("Error: Code generation failed: %s\n", e.what());
        return 1;
    } catch (...) {
        printf("Error: Unknown exception during code generation\n");
        return 1;
    }

    // 写入生成文件（强制 UTF-8，带 BOM 以便 g++ 识别）
    std::ofstream ofsCpp(cppFile, std::ios::binary);
    if (!ofsCpp)
    {
        printf("Error: Cannot write '%s'\n", cppFile.string().c_str());
        return 1;
    }
    // 写 UTF-8 BOM
    ofsCpp << "\xEF\xBB\xBF";
    ofsCpp << output.str();
    ofsCpp.close();

    std::ofstream ofsHpp(hppFile, std::ios::binary);
    if (!ofsHpp)
    {
        printf("Error: Cannot write '%s'\n", hppFile.string().c_str());
        return 1;
    }
    ofsHpp << "\xEF\xBB\xBF";
    ofsHpp << imports.str();
    ofsHpp.close();

    printf("  %s\n  %s\n", cppFile.string().c_str(), hppFile.string().c_str());

    // ---- 7. 编译 exe ----
    printf("[6/6] Compiling with g++...\n");

    fs::path exePath = sourcePath;
    exePath.replace_extension(".exe");

    // 基于 exe 自身位置动态计算工具路径（支持便携部署）
    fs::path compilerDir = getCompilerDir();
    // 候选路径列表：从 exe 自身位置向外扩展
    const auto candidateDirs = {
        compilerDir,
        compilerDir.parent_path(),
        compilerDir / "tools" / "bin",
        compilerDir.parent_path() / "tools" / "bin",
        fs::current_path() / "tools" / "bin"
    };
    fs::path gppPath;
    for (const auto &base : candidateDirs)
    {
        const auto gpp = base / "g++.exe";
        if (fs::exists(gpp))
        {
            gppPath = gpp;
            break;
        }
    }
    if (gppPath.empty())
    {
        printf("Error: g++ not found in any known location.\n");
        return 1;
    }
    if (gppPath.parent_path().string().find("tools") != std::string::npos)
        compilerDir = gppPath.parent_path();

    // 寻找 resource.o：从编译器目录、编译器父目录、源文件目录依次查找
    fs::path resourcePath;
    bool hasResource = false;
    resourcePath = compilerDir / "resource.o";
    if (!fs::exists(resourcePath))
        resourcePath = compilerDir.parent_path() / "resource.o";
    if (!fs::exists(resourcePath))
        resourcePath = sourceDir / "resource.o";
    if (fs::exists(resourcePath))
        hasResource = true;

    std::stringstream cmdStream;
    cmdStream << "\"" << gppPath.string() << "\"";
    cmdStream << " -std=c++17 -Og";
    if (ca.debugMode)
        cmdStream << " -g";
    cmdStream << " -finput-charset=UTF-8";
    cmdStream << " \"" << cppFile.string() << "\"";
    if (hasResource)
        cmdStream << " \"" << resourcePath.string() << "\"";
    cmdStream << " -o \"" << exePath.string() << "\"";
    cmdStream << " -I\"" << (compilerDir.parent_path() / "include").string() << "\"";
    cmdStream << " -I\"" << (compilerDir.parent_path() / "pslib").string() << "\"";
    cmdStream << " -I\"" << (compilerDir.parent_path() / "parameter").string() << "\"";
    cmdStream << " -luser32 -lgdi32 -lkernel32 -lcomctl32 -lcomdlg32 -lshell32 -ladvapi32 -mwindows";

    std::string cmd = cmdStream.str();
    printf("  Command: %s\n", cmd.c_str());

    STARTUPINFOA si = {sizeof(STARTUPINFOA)};
    PROCESS_INFORMATION pi;
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    if (!CreateProcessA(NULL, (LPSTR)cmd.c_str(), NULL, NULL, FALSE,
                        CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
    {
        printf("Error: Failed to start compiler.\n");
        return 1;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    if (exitCode != 0)
    {
        printf("Error: Compilation failed (exit code %lu).\n", (unsigned long)exitCode);
        return 1;
    }
    printf("  Compiled OK\n");
    printf("  Output: %s\n", exePath.string().c_str());

    // ---- 清理中间文件（--keep-cpp 时保留）----
    if (!ca.keepCpp)
    {
        try
        {
            fs::remove(cppFile);
            fs::remove(hppFile);
            printf("  Intermediate files cleaned.\n");
        }
        catch (...)
        {
            // 忽略清理失败
        }
    }

    printf("\n=== Build complete! ===\n");
    return 0;
}
