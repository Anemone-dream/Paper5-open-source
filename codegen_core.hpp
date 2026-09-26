// include/codegen/codegen_core.hpp
// Paper6 — 代码生成核心（完整版 + UTF-8 → GBK 乱码修复）

#ifndef PAPER6_CODEGEN_CORE_HPP
#define PAPER6_CODEGEN_CORE_HPP

#include "../core/common.hpp"
#include "../ast/ast.hpp"
#include <windows.h>
#include <set>
#include <vector>

namespace Paper6
{

    class CodeGeneratorCore
    {
    protected:
        std::stringstream &output;
        std::stringstream &imports;
        int &indentLevel;

        // 方法信息（codegen 查询用）
        struct ClassMethodInfo
        {
            std::string returnType;
            std::vector<std::pair<std::string, std::string>> params; // type,name
            bool isConstructor = false;
        };
        // 类信息：字段集合 + 方法集合
        struct ClassInfo
        {
            std::set<std::string> fields;
            std::map<std::string, ClassMethodInfo> methods;
        };

        // 派生类可设置这两个指针；为空时走保守/旧行为
        const std::map<std::string, ClassInfo> *classInfo = nullptr;
        std::map<std::string, std::string> *scope = nullptr; // varName -> className
        const std::set<std::string> *topLevelFuncs = nullptr; // 顶层函数名集合（用于 therebe(function, name)）
        const std::map<std::string, std::string> *usingDirectives = nullptr; // 类型别名映射

        // .all 赋值上下文：当设置时，.all 成员访问会替换为 _e
        std::string m_allReplaceTarget;

        // 静态上下文计数器（defer/when 唯一 ID 生成）
        int m_deferCounter = 0;
        int m_whenCounter = 0;

        // ===== 转义字符串（保留 UTF-8 字节，不做转码）=====
        // 生成的 C++ 源文件保持 UTF-8，g++ 用 -finput-charset=UTF-8 解析。
        // 运行时再用 utf8_to_acp / utf8_to_wide 把 UTF-8 转成系统 ACP 或宽字符。
        std::string escapeString(const std::string &str)
        {
            std::string result;
            result.reserve(str.size() + 8);
            for (unsigned char c : str)
            {
                if (c == '"')
                    result += "\\\"";
                else if (c == '\\')
                    result += "\\\\";
                else if (c == '\n')
                    result += "\\n";
                else if (c == '\r')
                    result += "\\r";
                else if (c == '\t')
                    result += "\\t";
                else if (c == '\0')
                    result += "\\0";
                else if (c < 0x20)
                {
                    // 不可打印控制字符用十六进制转义
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\x%02x", (unsigned)c);
                    result += buf;
                }
                else
                    result += (char)c;
            }
            return result;
        }

        void addLine(const std::string &line);
        // 主入口（分派）
        void generateExpr(const Expr *expr);
        void generateStmt(const Stmt *stmt);
        // 表达式分解
        void genLiteral(const LiteralExpr *expr);
        void genIdentifier(const IdentifierExpr *expr);
        void genBinary(const BinaryExpr *expr);
        void genUnary(const UnaryExpr *expr);
        void genCall(const CallExpr *expr);
        void genArray(const ArrayExpr *expr);
        void genIndex(const IndexExpr *expr);
        void genObjectCtor(const ObjectCtorExpr *expr);
        void genRange(const RangeExpr *expr);
        void genTernary(const TernaryExpr *expr);
        void genIs(const IsExpr *expr);
        void genTherebe(const TherebeExpr *expr);
        void genHave(const HaveExpr *expr);
        void genListComp(const ListComprehensionExpr *expr);
        // 语句分解
        void genVarDecl(const VarDeclStmt *stmt);
        void genExprStmt(const ExprStmt *stmt);
        void genIf(const IfStmt *stmt);
        void genReturn(const ReturnStmt *stmt);
        void genBlock(const BlockStmt *stmt);
        void genFor(const ForStmt *stmt);
        void genWhile(const WhileStmt *stmt);
        void genThrow(const ThrowStmt *stmt);
        void genTry(const TryStmt *stmt);
        void genDefer(const DeferStmt *stmt);
        void genExpect(const ExpectStmt *stmt);
        void genWhen(const WhenStmt *stmt);
        void collectCalls(const Expr *expr, std::set<std::string> &used);
        void collectCalls(const Stmt *stmt, std::set<std::string> &used);

    public:
        CodeGeneratorCore(std::stringstream &out, std::stringstream &imp, int &indent);
        virtual ~CodeGeneratorCore() = default;

        void generateValueDefinition();
        // 类型别名解析
        std::string resolveType(const std::string &typeName,
            const std::map<std::string, std::string> &usingDirectives) const;
        std::string generateVarDeclType(const std::string &paperType,
            const std::map<std::string, std::string> &usingDirectives) const;
    };

} // namespace Paper6

#endif