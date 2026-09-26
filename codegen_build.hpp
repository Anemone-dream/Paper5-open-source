// include/codegen/codegen_build.hpp
// Paper6 — 代码生成构建器

#ifndef PAPER6_CODEGEN_BUILD_HPP
#define PAPER6_CODEGEN_BUILD_HPP

#include "codegen_core.hpp"
#include "../pslib/PslibBootloader.hpp"
#include <fstream>
#include <filesystem>
#include <map>

namespace fs = std::filesystem;

namespace Paper6
{

    class CodeGenerator : public CodeGeneratorCore
    {
    private:
        const ReplacementTable &table;
        int controlIdCounter = 1000;
        std::map<std::string, int> controlIds;
        std::map<std::string, std::string> radioGroups;
        bool debugMode = false;

        // 当前控件的字体（在 generateComponent 中设置，emitCreateWindow 中使用）
        std::string currentFontName;
        int currentFontSize = 0;

        // Class codegen 上下文
        std::map<std::string, ClassInfo> _classInfo; // 实例（指针传给父类）
        std::map<std::string, std::string> _scope;   // 实例（指针传给父类）
        std::set<std::string> _topLevelFuncs;        // 实例（指针传给父类，用于 therebe 函数检查）

        int getControlId(const std::string &name);
        std::string colorToRGB(const std::string &hexColor);
        std::string generateFunctionCode(const FunctionEntry &entry);

        // 扫描 AST 中所有使用的控件类型
        void collectControlTypes(const Paper *paper, std::set<std::string> &types);
        // 基于 usedFunctions + 控件类型计算所需 include 列表
        void collectNeededIncludes(const std::set<std::string> &usedFunctions,
                                   const std::set<std::string> &controlTypes,
                                   std::vector<std::string> &includes);
        // 基于 usedFunctions 计算是否需要某些辅助函数
        bool needsUtf8Conv(const std::set<std::string> &usedFunctions);
        // 检查是否有控件设置了自定义 color/background 属性
        bool hasCustomColors(const Paper *paper);
        // debug 模式：在生成的语句前后插入日志和断点辅助代码
        void addDebugLine(const std::string &line);
        // 生成所有 class：写工厂函数 + 方法函数到 imports
        void generateAllClasses(const AST &ast);
        // 生成单个方法的 C++ 函数体（_this + 字段 auto& 别名）
        void generateClassMethodBody(const std::string &className,
                                     const ClassInfo &info,
                                     const ClassMethodInfo &m,
                                     const std::vector<std::unique_ptr<Stmt>> &body);

        void emitCreateWindow(const std::string &ctrlName,
                              const std::string &className,
                              const std::string &text,
                              DWORD style,
                              int x, int y, int w, int h,
                              int id);
        void generateComponent(const Component *comp);
        void generateEventDispatcher(const Paper *paper, const Script *script);
        void generatePaper(const Paper *paper, const Script *script);
        void generateScript(const Script *script);

    public:
        CodeGenerator(const ReplacementTable &t, std::stringstream &out,
                      std::stringstream &imp, int &indent);
        void generate(const AST &ast, const std::string &cppFile,
                      const std::string &hppFile, bool debug, bool injectPslib);
    };

} // namespace Paper6

#endif