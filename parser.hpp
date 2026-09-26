// include/parser/parser.hpp
// Paper6 — 语法分析器

#ifndef PAPER6_PARSER_HPP
#define PAPER6_PARSER_HPP

#include "../core/common.hpp"
#include "../core/token.hpp"
#include "../ast/ast.hpp"
#include "../lexer/lexer.hpp"
#include "../parameter/TypeSet.hpp"

namespace Paper6 {

class Parser {
private:
    vector<Token> tokens;
    size_t current;

    Token peek() const;
    Token peekNext() const;
    Token advance();
    bool isAtEnd() const;
    bool match(TokenType type);
    Token consume(TokenType type, const string& msg);

    unique_ptr<Expr> parseExpression();
    unique_ptr<Expr> parseAssignment();
    unique_ptr<Expr> parseEquality();
    unique_ptr<Expr> parseComparison();
    unique_ptr<Expr> parseTerm();
    unique_ptr<Expr> parseFactor();
    unique_ptr<Expr> parseUnary();
    unique_ptr<Expr> parsePrimary();
    // 解析 [...] 结构（区间 [a..b[,x]] / 旧三元 [a,b,c] / 方括号数组字面量）
    unique_ptr<Expr> parseBracketExpr();

    unique_ptr<Stmt> parseStatement();
    unique_ptr<Stmt> parseIfStmt();
    unique_ptr<Stmt> parseReturnStmt();
    unique_ptr<Stmt> parseBlock();
    unique_ptr<Stmt> parseForStmt();
    unique_ptr<Stmt> parseWhileStmt();
    unique_ptr<Stmt> parseThrowStmt();
    unique_ptr<Stmt> parseTryStmt();
    unique_ptr<Stmt> parseDeferStmt();
    unique_ptr<Stmt> parseExpectStmt();
    unique_ptr<Stmt> parseWhenStmt();

    void parseImport(AST& ast);
    void parseUsing(AST& ast);
    void parsePaper(AST& ast);
    void parseScript(AST& ast);
    void parseClass(AST& ast);
    void parseAble(AST& ast);

public:
    Parser(const vector<Token>& tokens);
    unique_ptr<AST> parse();
};

} // namespace Paper6

#endif