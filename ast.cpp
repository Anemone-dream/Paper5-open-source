// include/ast/ast.cpp
// Paper6 — AST 节点实现

#include "ast.hpp"

namespace Paper6
{

    // ===== LiteralExpr =====
    LiteralExpr::LiteralExpr(const Value &v) : value(v) {}

    // ===== IdentifierExpr =====
    IdentifierExpr::IdentifierExpr(const std::string &n) : name(n) {}

    // ===== BinaryExpr =====
    BinaryExpr::BinaryExpr(std::unique_ptr<Expr> l, const std::string &o, std::unique_ptr<Expr> r)
        : left(std::move(l)), op(o), right(std::move(r)) {}

    // ===== UnaryExpr =====
    UnaryExpr::UnaryExpr(const std::string &o, std::unique_ptr<Expr> opnd)
        : op(o), operand(std::move(opnd)) {}

    // ===== CallExpr =====
    CallExpr::CallExpr(const std::string &c) : callee(c) {}
    CallExpr::CallExpr(std::unique_ptr<Expr> tgt) : target(std::move(tgt)) {}

    // ===== ArrayExpr =====
    ArrayExpr::ArrayExpr(std::vector<std::unique_ptr<Expr>> elems)
        : elements(std::move(elems)) {}

    // ===== IndexExpr =====
    IndexExpr::IndexExpr(std::unique_ptr<Expr> arr, std::unique_ptr<Expr> idx)
        : array(std::move(arr)), index(std::move(idx)) {}

    // ===== RangeExpr =====
    RangeExpr::RangeExpr(std::unique_ptr<Expr> s, std::unique_ptr<Expr> e)
        : start(std::move(s)), end(std::move(e)) {}

    // ===== ListComprehensionExpr =====
    ListComprehensionExpr::ListComprehensionExpr(std::unique_ptr<Expr> out, const std::string &vn, std::unique_ptr<Expr> it)
        : outputExpr(std::move(out)), varName(vn), iterable(std::move(it)) {}

    // ===== TernaryExpr =====
    TernaryExpr::TernaryExpr(std::unique_ptr<Expr> c, std::unique_ptr<Expr> t, std::unique_ptr<Expr> f)
        : cond(std::move(c)), trueExpr(std::move(t)), falseExpr(std::move(f)) {}

    // ===== IsExpr =====
    IsExpr::IsExpr(std::unique_ptr<Expr> t, const std::string &tn)
        : target(std::move(t)), typeName(tn) {}

    // ===== ExprStmt =====
    ExprStmt::ExprStmt(std::unique_ptr<Expr> e) : expr(std::move(e)) {}

    // ===== VarDeclStmt =====
    VarDeclStmt::VarDeclStmt(const std::string &type, const std::string &name, std::unique_ptr<Expr> expr)
        : varType(type), varName(name), init(std::move(expr)) {}

    // ===== ReturnStmt =====
    ReturnStmt::ReturnStmt(std::unique_ptr<Expr> v) : value(std::move(v)) {}

    // ===== ThrowStmt =====
    ThrowStmt::ThrowStmt(std::unique_ptr<Expr> v) : value(std::move(v)) {}

    // ===== ObjectCtorExpr =====
    ObjectCtorExpr::ObjectCtorExpr(const std::string &cn) : className(cn) {}

    // ===== DeferStmt =====
    DeferStmt::DeferStmt(std::unique_ptr<Stmt> b) : body(std::move(b)) {}

    // ===== ExpectStmt =====
    ExpectStmt::ExpectStmt(std::unique_ptr<Expr> cond, std::unique_ptr<Expr> msg)
        : condition(std::move(cond)), message(std::move(msg)) {}

    // ===== TherebeExpr =====
    TherebeExpr::TherebeExpr(const std::string &k, const std::string &n) : kind(k), name(n) {}

    // ===== HaveExpr =====
    HaveExpr::HaveExpr(const std::string &cls, const std::string &mem) : className(cls), member(mem) {}

    // ===== WhenStmt =====
    WhenStmt::WhenStmt(std::unique_ptr<Expr> t, std::vector<WhenCase> c)
        : target(std::move(t)), cases(std::move(c)) {}

} // namespace Paper6