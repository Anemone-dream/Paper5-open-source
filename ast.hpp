// include/ast/ast.hpp
// Paper6 — AST 节点声明

#ifndef PAPER6_AST_HPP
#define PAPER6_AST_HPP

#include "../core/value.hpp"
#include <string>
#include <vector>
#include <memory>
#include <map>

namespace Paper6
{

    // ===== 表达式节点 =====
    struct Expr
    {
        virtual ~Expr() = default;
    };

    struct LiteralExpr : Expr
    {
        Value value;
        LiteralExpr(const Value &v);
    };

    struct IdentifierExpr : Expr
    {
        std::string name;
        IdentifierExpr(const std::string &n);
    };

    struct BinaryExpr : Expr
    {
        std::unique_ptr<Expr> left;
        std::string op;
        std::unique_ptr<Expr> right;
        BinaryExpr(std::unique_ptr<Expr> l, const std::string &o, std::unique_ptr<Expr> r);
    };

    struct UnaryExpr : Expr
    {
        std::string op;
        std::unique_ptr<Expr> operand;
        UnaryExpr(const std::string &o, std::unique_ptr<Expr> opnd);
    };

    struct CallExpr : Expr
    {
        std::string callee;                     // target 为空时使用
        std::unique_ptr<Expr> target;           // 非空时为表达式目标（成员/索引等组合调用）
        std::vector<std::unique_ptr<Expr>> args;
        CallExpr(const std::string &c);
        CallExpr(std::unique_ptr<Expr> tgt);
    };

    struct ArrayExpr : Expr
    {
        std::vector<std::unique_ptr<Expr>> elements;
        ArrayExpr(std::vector<std::unique_ptr<Expr>> elems);
    };

    struct IndexExpr : Expr
    {
        std::unique_ptr<Expr> array;
        std::unique_ptr<Expr> index;
        IndexExpr(std::unique_ptr<Expr> arr, std::unique_ptr<Expr> idx);
    };

    // ===== 区间表达式: [a..b] / [a..b, step] / [a..b, filterFunc()] =====
    // 注：filterFunc 在 parser 中必须是"空参函数调用形式"（例如 isPrime()），
    //     codegen 时会把当前迭代值作为唯一参数实际传入：isPrime(currentValue)
    struct RangeExpr : Expr
    {
        std::unique_ptr<Expr> start;
        std::unique_ptr<Expr> end;
        std::unique_ptr<Expr> step;           // 可空（默认1）；[a..b, 整数] 解析为 step
        std::string filterFunc;                // 可空（""表无过滤）；[a..b, foo()] 空参调用形式 -> filterFunc="foo"
        RangeExpr(std::unique_ptr<Expr> s, std::unique_ptr<Expr> e);
    };

    // ===== 列表推导式: [outputExpr for varName in iterable where? cond] =====
    // 例1: [x*x for x in [1..10]]
    // 例2: [x for x in [0..100] where x % 2 == 0]
    struct ListComprehensionExpr : Expr
    {
        std::unique_ptr<Expr> outputExpr;     // 输出表达式（每个元素的变换）
        std::string varName;                   // 迭代变量名
        std::unique_ptr<Expr> iterable;       // 可迭代表达式
        std::unique_ptr<Expr> whereExpr;      // 可空（nullptr 表无过滤）
        ListComprehensionExpr(std::unique_ptr<Expr> out, const std::string &vn, std::unique_ptr<Expr> it);
    };

    // ===== 三元表达式: cond ? trueExpr : falseExpr =====
    struct TernaryExpr : Expr
    {
        std::unique_ptr<Expr> cond;
        std::unique_ptr<Expr> trueExpr;
        std::unique_ptr<Expr> falseExpr;
        TernaryExpr(std::unique_ptr<Expr> c, std::unique_ptr<Expr> t, std::unique_ptr<Expr> f);
    };

    // ===== 类型判断表达式: is(expr, TypeName) =====
    // typeName: 类型关键字文本（"int"/"string"/"value"/"class" 等）或自定义类名/IDENTIFIER
    // 当 typeName=="class" 时判断 expr 是否为某个类的实例（typeName 不是内建类型且在 classes 中）
    struct IsExpr : Expr
    {
        std::unique_ptr<Expr> target;
        std::string typeName;
        IsExpr(std::unique_ptr<Expr> t, const std::string &tn);
    };

    // ===== 语句节点 =====
    struct Stmt
    {
        virtual ~Stmt() = default;
    };

    struct ExprStmt : Stmt
    {
        std::unique_ptr<Expr> expr;
        ExprStmt(std::unique_ptr<Expr> e);
    };

    struct VarDeclStmt : Stmt
    {
        std::string varType;
        std::string varName;
        std::unique_ptr<Expr> init;
        VarDeclStmt(const std::string &type, const std::string &name, std::unique_ptr<Expr> expr);
    };

    struct IfStmt : Stmt
    {
        std::unique_ptr<Expr> cond;
        std::vector<std::unique_ptr<Stmt>> thenBody;
        std::vector<std::unique_ptr<Stmt>> elseBody;
    };

    struct ReturnStmt : Stmt
    {
        std::unique_ptr<Expr> value;
        ReturnStmt(std::unique_ptr<Expr> v);
    };

    struct BlockStmt : Stmt
    {
        std::vector<std::unique_ptr<Stmt>> statements;
    };

    struct ForStmt : Stmt
    {
        std::string varType;                   // 空=value；兼容 int/double/string/bool/自定义类型
        std::string varName;
        std::unique_ptr<Expr> iterable;        // 冒号右侧：区间 / 数组字面量 / 变量 / 任意可迭代表达式
        std::vector<std::unique_ptr<Stmt>> body;
    };

    struct WhileStmt : Stmt
    {
        std::unique_ptr<Expr> cond;
        std::vector<std::unique_ptr<Stmt>> body;
    };

    struct ThrowStmt : Stmt
    {
        std::unique_ptr<Expr> value;
        ThrowStmt(std::unique_ptr<Expr> v);
    };

    struct TryStmt : Stmt
    {
        std::vector<std::unique_ptr<Stmt>> tryBody;
        std::string catchVar;
        std::vector<std::unique_ptr<Stmt>> catchBody;
    };

    struct DeferStmt : Stmt
    {
        std::unique_ptr<Stmt> body;
        DeferStmt(std::unique_ptr<Stmt> b);
    };

    struct ExpectStmt : Stmt
    {
        std::unique_ptr<Expr> condition;
        std::unique_ptr<Expr> message; // 可选
        ExpectStmt(std::unique_ptr<Expr> cond, std::unique_ptr<Expr> msg = nullptr);
    };

    // ===== when 编译期分支 =====
    struct WhenCase
    {
        std::string typePattern; // "int", "string", 或 "else"
        std::unique_ptr<Expr> result;
    };

    struct WhenStmt : Stmt
    {
        std::unique_ptr<Expr> target;
        std::vector<WhenCase> cases;
        WhenStmt(std::unique_ptr<Expr> t, std::vector<WhenCase> c);
    };

    // ===== 编译期查询 =====
    struct TherebeExpr : Expr
    {
        std::string kind; // "class", "function"
        std::string name;
        TherebeExpr(const std::string &k, const std::string &n);
    };

    struct HaveExpr : Expr
    {
        std::string className;
        std::string member; // ".name" 或 ".method"
        HaveExpr(const std::string &cls, const std::string &mem);
    };

    // ===== 属性 =====
    struct Property
    {
        std::string name;
        std::unique_ptr<Expr> value;
    };

    // ===== 组件 =====
    struct Component
    {
        std::string type;
        std::string name;
        std::vector<Property> props;
        std::vector<std::unique_ptr<Component>> children;
        std::map<std::string, std::vector<std::unique_ptr<Stmt>>> events;
    };

    struct Script;  // 前向声明，用于 Paper::script 字段

    // ===== 窗口 =====
    struct Paper
    {
        std::string name;
        std::vector<Property> props;
        std::vector<std::unique_ptr<Component>> children;
        std::unique_ptr<Script> script;  // xxx.script { ... } 块对应的脚本
    };

    // ===== 函数 =====
    struct FuncDef
    {
        std::string name;
        std::string returnType;
        std::vector<std::pair<std::string, std::string>> params;
        std::vector<std::unique_ptr<Stmt>> body;
    };

    // ===== 对象构造表达式: Student{name="张三", age=18} =====
    struct ObjectCtorExpr : Expr
    {
        std::string className;
        std::vector<std::pair<std::string, std::unique_ptr<Expr>>> args; // 命名参数
        ObjectCtorExpr(const std::string &cn);
    };

    // ===== 类成员变量 =====
    struct ClassField
    {
        std::string type;
        std::string name;
    };

    // ===== 类方法（含构造函数）=====
    struct ClassMethod
    {
        std::string name;                                        // 方法名（构造函数=类名）
        std::string returnType;                                  // 返回类型（构造函数为空）
        std::vector<std::pair<std::string, std::string>> params; // {type, name}，构造函数参数 type 为空
        std::vector<std::unique_ptr<Stmt>> body;
        bool isConstructor = false;
    };

    // ===== 类定义 =====
    struct ClassDef
    {
        std::string name;
        std::vector<ClassField> fields;
        std::vector<std::unique_ptr<ClassMethod>> methods;
        std::vector<std::string> baseClasses; // 继承的 able 接口
    };

    // ===== able 接口定义 =====
    struct AbleDef
    {
        std::string name;
        std::vector<std::unique_ptr<ClassMethod>> methods; // 接口声明的方法
    };

    // ===== 事件处理器 =====
    struct EventHandler
    {
        std::string componentName;
        std::string eventName;
        std::vector<std::unique_ptr<Stmt>> body;
    };

    // ===== 脚本 =====
    struct Script
    {
        std::string owner;
        std::vector<std::unique_ptr<FuncDef>> functions;
        std::vector<std::unique_ptr<EventHandler>> eventHandlers;
    };

    // ===== AST 根 =====
    struct AST
    {
        std::unique_ptr<Paper> paper;
        std::unique_ptr<Script> script;
        std::vector<std::string> imports;
        std::map<std::string, std::string> usingDirectives;
        std::vector<std::unique_ptr<ClassDef>> classes;
        std::vector<std::string> typenames; // 顶层 typename T; 声明的泛型参数名集合
        std::vector<AbleDef> abledefs;     // able 接口定义
    };

} // namespace Paper6

#endif