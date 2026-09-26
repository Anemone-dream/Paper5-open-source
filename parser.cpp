// include/parser/parser.cpp
// Paper6 — 语法分析器实现

#include "parser.hpp"
#include <stdexcept>
#include <cstdio>

namespace Paper6
{

    Parser::Parser(const vector<Token> &tokens) : tokens(tokens), current(0) {}

    Token Parser::peek() const
    {
        return current < tokens.size() ? tokens[current] : Token(TokenType::END_OF_FILE, "", 0, 0);
    }

    Token Parser::peekNext() const
    {
        return current + 1 < tokens.size() ? tokens[current + 1] : Token(TokenType::END_OF_FILE, "", 0, 0);
    }

    Token Parser::advance()
    {
        if (!isAtEnd())
            current++;
        return tokens[current - 1];
    }

    bool Parser::isAtEnd() const
    {
        return peek().type == TokenType::END_OF_FILE;
    }

    bool Parser::match(TokenType type)
    {
        if (peek().type == type)
        {
            advance();
            return true;
        }
        return false;
    }

    Token Parser::consume(TokenType type, const string &msg)
    {
        if (peek().type == type)
            return advance();
        printf("[PARSER ERROR] Expected %d, got %d at line %d: %s\n",
               (int)type, (int)peek().type, peek().line, msg.c_str());
        throw runtime_error(msg + " at line " + to_string(peek().line));
    }

    // ===== 表达式解析 =====
    unique_ptr<Expr> Parser::parseExpression()
    {
        auto expr = parseAssignment();
        // 处理成员访问 .xxx
        while (match(TokenType::OP_DOT))
        {
            string member = consume(TokenType::IDENTIFIER, "Expected member name").lexeme;
            auto right = make_unique<IdentifierExpr>(member);
            expr = make_unique<BinaryExpr>(move(expr), ".", move(right));
        }
        return expr;
    }
    unique_ptr<Expr> Parser::parseAssignment()
    {
        auto expr = parseEquality();
        // 三元运算符: cond ? trueExpr : falseExpr（优先级低于相等比较，高于赋值）
        if (match(TokenType::OP_QUESTION))
        {
            auto trueExpr = parseExpression();
            consume(TokenType::SEP_COLON, "Expected ':' in ternary expression");
            auto falseExpr = parseExpression();
            return make_unique<TernaryExpr>(move(expr), move(trueExpr), move(falseExpr));
        }
        if (match(TokenType::OP_ASSIGN))
        {
            auto right = parseAssignment();
            return make_unique<BinaryExpr>(move(expr), "=", move(right));
        }
        return expr;
    }

    unique_ptr<Expr> Parser::parseEquality()
    {
        auto expr = parseComparison();
        while (match(TokenType::OP_EQ) || match(TokenType::OP_NEQ))
        {
            string op = tokens[current - 1].lexeme;
            auto right = parseComparison();
            expr = make_unique<BinaryExpr>(move(expr), op, move(right));
        }
        return expr;
    }

    unique_ptr<Expr> Parser::parseComparison()
    {
        auto expr = parseTerm();
        while (match(TokenType::OP_LT) || match(TokenType::OP_GT) ||
               match(TokenType::OP_LE) || match(TokenType::OP_GE))
        {
            string op = tokens[current - 1].lexeme;
            auto right = parseTerm();
            expr = make_unique<BinaryExpr>(move(expr), op, move(right));
        }
        return expr;
    }

    unique_ptr<Expr> Parser::parseTerm()
    {
        auto expr = parseFactor();
        while (match(TokenType::OP_PLUS) || match(TokenType::OP_MINUS))
        {
            string op = tokens[current - 1].lexeme;
            auto right = parseFactor();
            expr = make_unique<BinaryExpr>(move(expr), op, move(right));
        }
        return expr;
    }

    unique_ptr<Expr> Parser::parseFactor()
    {
        auto expr = parseUnary();
        while (match(TokenType::OP_MUL) || match(TokenType::OP_DIV) || match(TokenType::OP_MOD))
        {
            string op = tokens[current - 1].lexeme;
            auto right = parseUnary();
            expr = make_unique<BinaryExpr>(move(expr), op, move(right));
        }
        return expr;
    }

    unique_ptr<Expr> Parser::parseUnary()
    {
        if (match(TokenType::OP_NOT) || match(TokenType::OP_MINUS))
        {
            string op = tokens[current - 1].lexeme;
            auto right = parseUnary();
            return make_unique<UnaryExpr>(op, move(right));
        }
        return parsePrimary();
    }

    unique_ptr<Expr> Parser::parsePrimary()
    {
        Token tok = peek();

        // ---- is(expr, TypeName) 类型判断 ----
        if (match(TokenType::KW_IS))
        {
            consume(TokenType::SEP_LPAREN, "Expected '(' after 'is'");
            auto target = parseExpression();
            consume(TokenType::SEP_COMMA, "Expected ',' in is()");
            Token typeTok = peek();
            string typeName;
            bool isTypeKwTok = (typeTok.type == TokenType::KW_VALUE || typeTok.type == TokenType::KW_INT ||
                                typeTok.type == TokenType::KW_DOUBLE || typeTok.type == TokenType::KW_STRING ||
                                typeTok.type == TokenType::KW_BOOL || typeTok.type == TokenType::KW_ARRAY ||
                                typeTok.type == TokenType::KW_CONTAINER || typeTok.type == TokenType::KW_MAP ||
                                typeTok.type == TokenType::KW_CLASS || typeTok.type == TokenType::KW_TYPE ||
                                typeTok.type == TokenType::IDENTIFIER);
            if (!isTypeKwTok)
            {
                throw runtime_error("Expected type name as second argument to is() at line " + to_string(typeTok.line));
            }
            typeName = advance().lexeme;
            consume(TokenType::SEP_RPAREN, "Expected ')' after is() arguments");
            return make_unique<IsExpr>(move(target), typeName);
        }

        // ---- therebe(kind, name) 编译期查询 ----
        if (match(TokenType::KW_THEREBE))
        {
            consume(TokenType::SEP_LPAREN, "Expected '(' after 'therebe'");
            string kind;
            TokenType kt = peek().type;
            if (kt == TokenType::KW_CLASS || kt == TokenType::KW_FUNCTION ||
                kt == TokenType::KW_MAP || kt == TokenType::KW_ABLE ||
                kt == TokenType::IDENTIFIER)
            {
                kind = advance().lexeme;
            }
            else
            {
                throw runtime_error("Expected kind (class/function) in therebe() at line " + to_string(peek().line));
            }
            consume(TokenType::SEP_COMMA, "Expected ',' in therebe()");
            string name = consume(TokenType::IDENTIFIER, "Expected name in therebe()").lexeme;
            consume(TokenType::SEP_RPAREN, "Expected ')' after therebe()");
            return make_unique<TherebeExpr>(kind, name);
        }

        // ---- have(className, .member) 编译期查询 ----
        if (match(TokenType::KW_HAVE))
        {
            consume(TokenType::SEP_LPAREN, "Expected '(' after 'have'");
            string className = consume(TokenType::IDENTIFIER, "Expected class name").lexeme;
            consume(TokenType::SEP_COMMA, "Expected ',' in have()");
            string member;
            if (match(TokenType::OP_DOT))
            {
                member = "." + consume(TokenType::IDENTIFIER, "Expected member name").lexeme;
            }
            else
            {
                member = consume(TokenType::IDENTIFIER, "Expected member name").lexeme;
            }
            consume(TokenType::SEP_RPAREN, "Expected ')' after have()");
            return make_unique<HaveExpr>(className, member);
        }

        // ---- 字面量 ----
        if (tok.type == TokenType::LIT_INT)
        {
            advance();
            return make_unique<LiteralExpr>(tok.literalValue);
        }
        if (tok.type == TokenType::LIT_FLOAT)
        {
            advance();
            return make_unique<LiteralExpr>(tok.literalValue);
        }
        if (tok.type == TokenType::LIT_STRING)
        {
            advance();
            return make_unique<LiteralExpr>(tok.literalValue);
        }
        if (tok.type == TokenType::LIT_CHAR)
        {
            advance();
            return make_unique<LiteralExpr>(tok.literalValue);
        }
        if (tok.type == TokenType::LIT_COLOR)
        {
            advance();
            return make_unique<LiteralExpr>(Value("color", tok.literalValue.asString()));
        }

        // ---- 关键字 ----
        if (match(TokenType::KW_TRUE))
            return make_unique<LiteralExpr>(Value(true));
        if (match(TokenType::KW_FALSE))
            return make_unique<LiteralExpr>(Value(false));
        if (match(TokenType::KW_NULL))
            return make_unique<LiteralExpr>(Value());

        // ---- 数组字面量 {1,2,3} ----
        if (match(TokenType::SEP_LBRACE))
        {
            vector<unique_ptr<Expr>> elements;
            if (!match(TokenType::SEP_RBRACE))
            {
                do
                {
                    elements.push_back(parseExpression());
                } while (match(TokenType::SEP_COMMA));
                consume(TokenType::SEP_RBRACE, "Expected '}'");
            }
            return make_unique<ArrayExpr>(move(elements));
        }

        // ===== 标识符 / 成员访问 / 索引 / 函数调用 =====
        if (match(TokenType::IDENTIFIER))
        {
            string name = tokens[current - 1].lexeme;

            // ---- 对象构造: ClassName{key=value, ...} ----
            if (peek().type == TokenType::SEP_LBRACE)
            {
                advance(); // 消费 {
                auto ctor = make_unique<ObjectCtorExpr>(name);
                if (!match(TokenType::SEP_RBRACE))
                {
                    do
                    {
                        string key = consume(TokenType::IDENTIFIER, "Expected field name").lexeme;
                        consume(TokenType::OP_ASSIGN, "Expected '='");
                        auto val = parseExpression();
                        ctor->args.push_back({key, move(val)});
                    } while (match(TokenType::SEP_COMMA));
                    consume(TokenType::SEP_RBRACE, "Expected '}'");
                }
                return ctor;
            }

            unique_ptr<Expr> expr = make_unique<IdentifierExpr>(name);

            // ---- 成员访问: .xxx (接受 IDENTIFIER 或 KW_TYPE) ----
            while (match(TokenType::OP_DOT))
            {
                if (peek().type == TokenType::IDENTIFIER || peek().type == TokenType::KW_TYPE)
                {
                    string member = advance().lexeme;
                    auto right = make_unique<IdentifierExpr>(member);
                    expr = make_unique<BinaryExpr>(move(expr), ".", move(right));
                }
                else
                {
                    throw runtime_error("Expected member name at line " + to_string(peek().line));
                }
            }

            // ---- 索引访问: [xxx] ----
            if (match(TokenType::SEP_LBRACKET))
            {
                auto idx = parseExpression();
                consume(TokenType::SEP_RBRACKET, "Expected ']'");
                return make_unique<IndexExpr>(move(expr), move(idx));
            }

            // ---- 函数调用: (xxx) ----
            if (match(TokenType::SEP_LPAREN))
            {
                unique_ptr<CallExpr> call;
                if (auto *id = dynamic_cast<IdentifierExpr*>(expr.get())) {
                    // 普通 identifier 调用: name()
                    call = make_unique<CallExpr>(id->name);
                } else {
                    // 组合表达式调用: s.display() 或 arr[0](x) 等
                    call = make_unique<CallExpr>(move(expr));
                    expr.reset();
                }
                if (!match(TokenType::SEP_RPAREN))
                {
                    do
                    {
                        call->args.push_back(parseExpression());
                    } while (match(TokenType::SEP_COMMA));
                    consume(TokenType::SEP_RPAREN, "Expected ')'");
                }
                return call;
            }

            return expr;
        }

        // ---- 括号表达式 ----
        if (match(TokenType::SEP_LPAREN))
        {
            auto expr = parseExpression();
            consume(TokenType::SEP_RPAREN, "Expected ')'");
            return expr;
        }

        // ---- 区间 / 方括号数组 ----
        if (match(TokenType::SEP_LBRACKET))
        {
            return parseBracketExpr();
        }

        throw runtime_error("Expected expression at line " + to_string(peek().line));
    }

    // ===== parseBracketExpr: 解析 [...] 结构 =====
    //  1) [a..b]         / [a..b, step]        / [a..b, filter()]  → RangeExpr
    //  2) [a, b, c]                                                      → 旧三元兼容 → RangeExpr(a,b,c step=c)
    //  3) [a, b, c, d...] 其它长度                                           → ArrayExpr（方括号数组字面量）
    unique_ptr<Expr> Parser::parseBracketExpr()
    {
        // 注意：调用者已消费了 SEP_LBRACKET
        auto first = parseExpression();

        // ---- 列表推导式: [outputExpr for varName in iterable where? cond] ----
        if (match(TokenType::KW_FOR))
        {
            // varName
            if (peek().type != TokenType::IDENTIFIER)
                throw runtime_error("Expected variable name after 'for' in list comprehension at line " + to_string(peek().line));
            string varName = peek().lexeme;
            advance();

            // in
            if (!match(TokenType::KW_IN))
                throw runtime_error("Expected 'in' in list comprehension at line " + to_string(peek().line));

            // iterable
            auto iterable = parseExpression();

            auto lc = make_unique<ListComprehensionExpr>(move(first), varName, move(iterable));

            // optional where
            if (match(TokenType::KW_WHERE))
            {
                lc->whereExpr = parseExpression();
            }

            consume(TokenType::SEP_RBRACKET, "Expected ']' at end of list comprehension");
            return lc;
        }

        // ---- 区间语法: first..end ----
        if (match(TokenType::OP_RANGE))
        {
            auto end = parseExpression();
            auto range = make_unique<RangeExpr>(move(first), move(end));
            if (match(TokenType::SEP_COMMA))
            {
                auto extra = parseExpression();
                // 判形态：空参 CallExpr (无 target, args 空) → 过滤函数名；其它→步长
                if (auto *call = dynamic_cast<CallExpr*>(extra.get()))
                {
                    if (call->args.empty() && !call->target && !call->callee.empty())
                        range->filterFunc = call->callee;
                    else
                        range->step = move(extra);
                }
                else
                {
                    range->step = move(extra);
                }
            }
            consume(TokenType::SEP_RBRACKET, "Expected ']' at end of range");
            return range;
        }

        // ---- 逗号序列：旧三元 [a,b,c] 或 数组 [a,b,c,d,...] ----
        vector<unique_ptr<Expr>> elems;
        elems.push_back(move(first));
        while (match(TokenType::SEP_COMMA))
        {
            elems.push_back(parseExpression());
        }
        consume(TokenType::SEP_RBRACKET, "Expected ']'");

        if (elems.size() == 3)
        {
            // 旧三元兼容： [start, end, step] → RangeExpr
            auto range = make_unique<RangeExpr>(move(elems[0]), move(elems[1]));
            range->step = move(elems[2]);
            return range;
        }
        // 否则：方括号数组字面量
        return make_unique<ArrayExpr>(move(elems));
    }

    // ===== 语句解析 =====
    unique_ptr<Stmt> Parser::parseStatement()
    {
        if (match(TokenType::KW_IF))
            return parseIfStmt();
        if (match(TokenType::KW_RETURN))
            return parseReturnStmt();
        if (match(TokenType::KW_FOR))
            return parseForStmt();
        if (match(TokenType::KW_WHILE))
            return parseWhileStmt();
        if (match(TokenType::KW_THROW))
            return parseThrowStmt();
        if (match(TokenType::KW_TRY))
            return parseTryStmt();
        if (match(TokenType::KW_DEFER))
            return parseDeferStmt();
        if (match(TokenType::KW_EXPECT))
            return parseExpectStmt();
        if (match(TokenType::KW_WHEN))
            return parseWhenStmt();

        // ===== 块语句 =====
        if (match(TokenType::SEP_LBRACE))
        {
            auto block = make_unique<BlockStmt>();
            while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
            {
                block->statements.push_back(parseStatement());
            }
            consume(TokenType::SEP_RBRACE, "Expected '}'");
            return block;
        }

        // ===== 变量声明 =====
        if (match(TokenType::KW_VALUE) || match(TokenType::KW_INT) ||
            match(TokenType::KW_DOUBLE) || match(TokenType::KW_STRING) ||
            match(TokenType::KW_BOOL) || match(TokenType::KW_TYPE) ||
            match(TokenType::KW_ARRAY) || match(TokenType::KW_CONTAINER) ||
            match(TokenType::KW_MAP))
        {

            string varType = tokens[current - 1].lexeme;
            // 泛型类型: array<int> （lexer 中 < > 现统一为 OP_LT/OP_GT）
            if (match(TokenType::OP_LT))
            {
                int depth = 1;
                while (!isAtEnd() && depth > 0)
                {
                    Token t = peek();
                    if (t.type == TokenType::OP_LT)
                        depth++;
                    else if (t.type == TokenType::OP_GT)
                        depth--;
                    advance();
                }
            }

            // 变量名
            string varName;
            if (peek().type == TokenType::IDENTIFIER || peek().type == TokenType::KW_TYPE)
            {
                varName = advance().lexeme;
            }
            else
            {
                throw runtime_error("Expected variable name at line " + to_string(peek().line));
            }

            if (peek().type == TokenType::OP_ASSIGN)
            {
                advance();
                auto init = parseExpression();
                consume(TokenType::SEP_SEMICOLON, "Expected ';'");
                return make_unique<VarDeclStmt>(varType, varName, move(init));
            }
            else
            {
                consume(TokenType::SEP_SEMICOLON, "Expected ';'");
                return make_unique<VarDeclStmt>(varType, varName, nullptr);
            }
        }

        // ===== 用户自定义类型变量声明: Student s = ... =====
        // IDENTIFIER 后跟 IDENTIFIER 表示"类型 名字"
        if (peek().type == TokenType::IDENTIFIER && peekNext().type == TokenType::IDENTIFIER)
        {
            string varType = advance().lexeme;
            // 泛型类型
            if (match(TokenType::OP_LT))
            {
                int depth = 1;
                while (!isAtEnd() && depth > 0)
                {
                    if (peek().type == TokenType::OP_LT)
                        depth++;
                    else if (peek().type == TokenType::OP_GT)
                        depth--;
                    advance();
                }
            }
            string varName = consume(TokenType::IDENTIFIER, "Expected variable name").lexeme;
            if (match(TokenType::OP_ASSIGN))
            {
                auto init = parseExpression();
                consume(TokenType::SEP_SEMICOLON, "Expected ';'");
                return make_unique<VarDeclStmt>(varType, varName, move(init));
            }
            consume(TokenType::SEP_SEMICOLON, "Expected ';'");
            return make_unique<VarDeclStmt>(varType, varName, nullptr);
        }

        // ===== 表达式语句 =====
        auto expr = parseExpression();
        consume(TokenType::SEP_SEMICOLON, "Expected ';'");
        return make_unique<ExprStmt>(move(expr));
    }

    unique_ptr<Stmt> Parser::parseIfStmt()
    {
        consume(TokenType::SEP_LPAREN, "Expected '('");
        auto cond = parseExpression();
        consume(TokenType::SEP_RPAREN, "Expected ')'");

        auto stmt = make_unique<IfStmt>();
        stmt->cond = move(cond);

        // 直接解析 then 分支（可以是块或单条语句）
        stmt->thenBody.push_back(parseStatement());

        if (match(TokenType::KW_ELSE))
        {
            stmt->elseBody.push_back(parseStatement());
        }
        return stmt;
    }

    unique_ptr<Stmt> Parser::parseReturnStmt()
    {
        if (match(TokenType::SEP_SEMICOLON))
        {
            return make_unique<ReturnStmt>(nullptr);
        }
        auto expr = parseExpression();
        consume(TokenType::SEP_SEMICOLON, "Expected ';'");
        return make_unique<ReturnStmt>(move(expr));
    }

    unique_ptr<Stmt> Parser::parseBlock()
    {
        auto block = make_unique<BlockStmt>();
        consume(TokenType::SEP_LBRACE, "Expected '{'");
        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
        {
            block->statements.push_back(parseStatement());
        }
        consume(TokenType::SEP_RBRACE, "Expected '}'");
        return block;
    }

    unique_ptr<Stmt> Parser::parseForStmt()
    {
        consume(TokenType::SEP_LPAREN, "Expected '('");

        string varType;
        string varName;

        // 情况 1: 前缀是内建类型关键字 → 确定是 varType
        TokenType t = peek().type;
        if (t == TokenType::KW_VALUE || t == TokenType::KW_INT ||
            t == TokenType::KW_DOUBLE || t == TokenType::KW_STRING ||
            t == TokenType::KW_BOOL ||
            t == TokenType::KW_ARRAY || t == TokenType::KW_CONTAINER ||
            t == TokenType::KW_MAP || t == TokenType::KW_TYPE)
        {
            advance();
            varType = tokens[current - 1].lexeme;
            varName = consume(TokenType::IDENTIFIER, "Expected variable name after type").lexeme;
        }
        else if (t == TokenType::IDENTIFIER)
        {
            // 情况 2A: IDENTIFIER IDENTIFIER → varType(自定义) + varName（如 Student s）
            // 情况 2B: IDENTIFIER ':'       → varType 空 + varName
            if (peekNext().type == TokenType::IDENTIFIER)
            {
                advance(); // varType
                varType = tokens[current - 1].lexeme;
                varName = consume(TokenType::IDENTIFIER, "Expected variable name").lexeme;
            }
            else
            {
                advance();
                varName = tokens[current - 1].lexeme;
            }
        }
        else
        {
            throw runtime_error("Expected type keyword or variable name at line "
                                + to_string(peek().line)
                                + " (got '" + peek().lexeme + "' type=" + to_string((int)peek().type) + ")");
        }

        consume(TokenType::SEP_COLON, "Expected ':' in for-each");

        // 冒号右侧：接受任意可迭代表达式（区间 / 数组 / 变量 / 调用返回 ...）
        unique_ptr<Expr> iterable = parseExpression();

        consume(TokenType::SEP_RPAREN, "Expected ')'");

        auto stmt = make_unique<ForStmt>();
        stmt->varType = varType;
        stmt->varName = varName;
        stmt->iterable = move(iterable);

        // 交给 parseStatement 处理块或单条语句
        auto body = parseStatement();
        if (auto *blk = dynamic_cast<BlockStmt *>(body.get()))
        {
            for (auto &s : blk->statements)
                stmt->body.push_back(move(s));
        }
        else if (body)
        {
            stmt->body.push_back(move(body));
        }
        return stmt;
    }

    unique_ptr<Stmt> Parser::parseWhileStmt()
    {
        consume(TokenType::SEP_LPAREN, "Expected '('");
        auto cond = parseExpression();
        consume(TokenType::SEP_RPAREN, "Expected ')'");
        auto stmt = make_unique<WhileStmt>();
        stmt->cond = move(cond);
        // 交给 parseStatement 处理块或单条语句（它会识别 { 并开 BlockStmt）
        auto body = parseStatement();
        if (auto *blk = dynamic_cast<BlockStmt *>(body.get()))
        {
            for (auto &s : blk->statements)
                stmt->body.push_back(move(s));
        }
        else if (body)
        {
            stmt->body.push_back(move(body));
        }
        return stmt;
    }

    unique_ptr<Stmt> Parser::parseThrowStmt()
    {
        auto expr = parseExpression();
        consume(TokenType::SEP_SEMICOLON, "Expected ';'");
        auto stmt = make_unique<ThrowStmt>(move(expr));
        return stmt;
    }

    unique_ptr<Stmt> Parser::parseTryStmt()
    {
        auto stmt = make_unique<TryStmt>();
        consume(TokenType::SEP_LBRACE, "Expected '{'");
        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
        {
            stmt->tryBody.push_back(parseStatement());
        }
        consume(TokenType::SEP_RBRACE, "Expected '}'");
        consume(TokenType::KW_CATCH, "Expected 'catch'");
        consume(TokenType::SEP_LPAREN, "Expected '('");
        stmt->catchVar = consume(TokenType::IDENTIFIER, "Expected catch variable").lexeme;
        consume(TokenType::SEP_RPAREN, "Expected ')'");
        consume(TokenType::SEP_LBRACE, "Expected '{'");
        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
        {
            stmt->catchBody.push_back(parseStatement());
        }
        consume(TokenType::SEP_RBRACE, "Expected '}'");
        return stmt;
    }

    // ===== defer 语句: defer <stmt>; =====
    unique_ptr<Stmt> Parser::parseDeferStmt()
    {
        auto body = parseStatement();
        return make_unique<DeferStmt>(move(body));
    }

    // ===== expect 语句: expect <cond>[, <msg>]; =====
    unique_ptr<Stmt> Parser::parseExpectStmt()
    {
        auto cond = parseExpression();
        unique_ptr<Expr> msg = nullptr;
        if (match(TokenType::SEP_COMMA))
        {
            msg = parseExpression();
        }
        consume(TokenType::SEP_SEMICOLON, "Expected ';' after expect");
        return make_unique<ExpectStmt>(move(cond), move(msg));
    }

    // ===== when 语句: when (expr) { is Type -> result; else -> result; } =====
    unique_ptr<Stmt> Parser::parseWhenStmt()
    {
        consume(TokenType::SEP_LPAREN, "Expected '(' after 'when'");
        auto target = parseExpression();
        consume(TokenType::SEP_RPAREN, "Expected ')' after when condition");
        consume(TokenType::SEP_LBRACE, "Expected '{' after when");
        std::vector<WhenCase> cases;
        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
        {
            WhenCase wc;
            if (match(TokenType::KW_IS))
            {
                // 类型名可以是 keyword(int, string, etc.) 或 IDENTIFIER
                string typeName;
                TokenType pt = peek().type;
                if (pt == TokenType::KW_VALUE || pt == TokenType::KW_INT ||
                    pt == TokenType::KW_DOUBLE || pt == TokenType::KW_STRING ||
                    pt == TokenType::KW_BOOL || pt == TokenType::KW_ARRAY ||
                    pt == TokenType::KW_CONTAINER || pt == TokenType::KW_MAP ||
                    pt == TokenType::KW_FUNCTION || pt == TokenType::KW_TYPE ||
                    pt == TokenType::KW_VOID ||
                    pt == TokenType::IDENTIFIER)
                {
                    typeName = advance().lexeme;
                }
                else
                {
                    throw runtime_error("Expected type name after 'is' in when statement at line " + to_string(peek().line));
                }
                wc.typePattern = typeName;
            }
            else if (match(TokenType::KW_ELSE))
            {
                wc.typePattern = "else";
            }
            else
            {
                throw runtime_error("Expected 'is' or 'else' in when statement at line " + to_string(peek().line));
            }
            consume(TokenType::OP_ARROW, "Expected '->' in when case");
            wc.result = parseExpression();
            consume(TokenType::SEP_SEMICOLON, "Expected ';' after when case");
            cases.push_back(move(wc));
        }
        consume(TokenType::SEP_RBRACE, "Expected '}' after when");
        return make_unique<WhenStmt>(move(target), move(cases));
    }

    // ===== 顶层解析 =====
    void Parser::parseImport(AST &ast)
    {
        string path = consume(TokenType::LIT_STRING, "Expected import path").lexeme;
        ast.imports.push_back(path);
        consume(TokenType::SEP_SEMICOLON, "Expected ';'");
    }

    void Parser::parseUsing(AST &ast)
    {
        // using type MyInt = int; // 类型别名
        if (match(TokenType::KW_TYPE))
        {
            string aliasName = consume(TokenType::IDENTIFIER, "Expected type alias name").lexeme;
            consume(TokenType::OP_ASSIGN, "Expected '=' in using type");
            string actualType;
            if (peek().type == TokenType::KW_INT || peek().type == TokenType::KW_DOUBLE ||
                peek().type == TokenType::KW_STRING || peek().type == TokenType::KW_BOOL ||
                peek().type == TokenType::KW_VALUE || peek().type == TokenType::KW_TYPE)
            {
                actualType = advance().lexeme;
            }
            else
            {
                actualType = consume(TokenType::IDENTIFIER, "Expected type name").lexeme;
            }
            consume(TokenType::SEP_SEMICOLON, "Expected ';'");
            ast.usingDirectives[aliasName] = actualType; // 存储为 key=alias, value=actualType
            return;
        }

        // using key = "value"; // 通用键值指令
        if (isAtEnd())
        {
            throw runtime_error("Expected using key at line " + to_string(peek().line));
        }
        string key = peek().lexeme;
        advance();

        string value = consume(TokenType::LIT_STRING, "Expected using value").lexeme;
        ast.usingDirectives[key] = value;
        consume(TokenType::SEP_SEMICOLON, "Expected ';'");
    }

    void Parser::parsePaper(AST &ast)
    {
        auto paper = make_unique<Paper>();
        paper->name = consume(TokenType::IDENTIFIER, "Expected paper name").lexeme;
        consume(TokenType::SEP_LBRACE, "Expected '{'");
        int lineCount = 0;
        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
        {
            lineCount++;
            // ============================================================
            // 先尝试解析组件（控件）
            // 格式: type name { ... }
            // ============================================================
            if (peek().type == TokenType::IDENTIFIER || peek().type == TokenType::KW_TYPE)
            {
                size_t saved = current;
                string compType = peek().lexeme;
                advance(); // 消费类型名

                // 检查是否是组件：后面跟着 IDENTIFIER 和 {
                if (peek().type == TokenType::IDENTIFIER)
                {
                    string compName = peek().lexeme;
                    advance(); // 消费控件名

                    if (peek().type == TokenType::SEP_LBRACE)
                    {
                        // 确认是组件，回退并重新解析
                        current = saved;
                        // 重新消费
                        compType = advance().lexeme;
                        compName = consume(TokenType::IDENTIFIER, "Expected component name").lexeme;

                        auto comp = make_unique<Component>();
                        comp->type = compType;
                        comp->name = compName;

                        consume(TokenType::SEP_LBRACE, "Expected '{'");
                        int compLineCount = 0;
                        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
                        {
                            compLineCount++;
                            // 解析属性: key = value;
                            if (peek().type == TokenType::IDENTIFIER || peek().type == TokenType::KW_TYPE)
                            {
                                size_t savedProp = current;
                                string propName = advance().lexeme;
                                if (match(TokenType::OP_ASSIGN))
                                {
                                    auto val = parseExpression();
                                    if (match(TokenType::SEP_SEMICOLON))
                                    {
                                        Property prop{propName, move(val)};
                                        comp->props.push_back(move(prop));
                                        continue;
                                    }
                                }
                                current = savedProp;
                            }

                            // 事件: on event { ... }
                            if (match(TokenType::KW_ON))
                            {
                                string eventName = consume(TokenType::IDENTIFIER, "Expected event name").lexeme;
                                consume(TokenType::SEP_LBRACE, "Expected '{'");
                                auto handler = make_unique<EventHandler>();
                                handler->componentName = compName;
                                handler->eventName = eventName;
                                while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
                                {
                                    handler->body.push_back(parseStatement());
                                }
                                consume(TokenType::SEP_RBRACE, "Expected '}'");
                                // 存储事件
                                comp->events[eventName] = std::move(handler->body);
                                continue;
                            }

                            // 未知内容，跳过
                            advance();
                        }
                        consume(TokenType::SEP_RBRACE, "Expected '}'");
                        paper->children.push_back(move(comp));
                        continue; // 回到主循环
                    }
                }
                // 不是组件，回退
                current = saved;
            }

            // ============================================================
            // 尝试解析属性: key = value;
            // ============================================================
            if (peek().type == TokenType::IDENTIFIER || peek().type == TokenType::KW_TYPE)
            {
                size_t saved = current;
                string propName = advance().lexeme;
                if (match(TokenType::OP_ASSIGN))
                {
                    auto val = parseExpression();
                    if (match(TokenType::SEP_SEMICOLON))
                    {
                        Property prop{propName, move(val)};
                        paper->props.push_back(move(prop));
                        continue;
                    }
                }
                current = saved;
            }

            // ============================================================
            // 跳过未知 token
            // ============================================================
            advance();
        }

        consume(TokenType::SEP_RBRACE, "Expected '}'");
        ast.paper = move(paper);
    }

    void Parser::parseScript(AST &ast)
    {
        string owner = ast.paper ? ast.paper->name : "";
        auto script = make_unique<Script>();
        script->owner = owner;
        consume(TokenType::SEP_LBRACE, "Expected '{'");
        int lineCount = 0;
        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
        {
            lineCount++;
            // ===== 1. on 事件绑定: on xxx.click { ... } =====
            if (match(TokenType::KW_ON))
            {
                string target = consume(TokenType::IDENTIFIER, "Expected target name").lexeme;
                consume(TokenType::OP_DOT, "Expected '.'");
                string eventName = consume(TokenType::IDENTIFIER, "Expected event name").lexeme;
                consume(TokenType::SEP_LBRACE, "Expected '{'");
                auto handler = make_unique<EventHandler>();
                handler->componentName = target;
                handler->eventName = eventName;

                while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
                {
                    handler->body.push_back(parseStatement());
                }
                consume(TokenType::SEP_RBRACE, "Expected '}'");
                script->eventHandlers.push_back(move(handler));
                continue;
            }

            // ===== 2. component.event { ... } =====
            if (peek().type == TokenType::IDENTIFIER)
            {
                string compName = advance().lexeme;
                if (match(TokenType::OP_DOT))
                {
                    string eventName = consume(TokenType::IDENTIFIER, "Expected event name").lexeme;
                    auto handler = make_unique<EventHandler>();
                    handler->componentName = compName;
                    handler->eventName = eventName;
                    consume(TokenType::SEP_LBRACE, "Expected '{'");
                    while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
                    {
                        handler->body.push_back(parseStatement());
                    }
                    consume(TokenType::SEP_RBRACE, "Expected '}'");
                    script->eventHandlers.push_back(move(handler));
                    continue;
                }
                // 如果不是事件，可能是函数
                // 回退并尝试解析函数
                current--;
            }

            // ===== 3. 类定义（script 内部）=====
            if (match(TokenType::KW_CLASS))
            {
                // match 已消费 KW_CLASS，指针已在类名上，parseClass 第一行就是 consume IDENTIFIER(class name)
                parseClass(ast);
                continue;
            }

            // ===== 3.5 函数定义: [returnType] funcName(paramType paramName, ...) { ... } =====
            // returnType 可以是类型关键字（value/int/double/string/bool/array/container/map/function/type）
            // 或 IDENTIFIER（void / 自定义类型）
            {
                TokenType pt = peek().type;
                bool isTypeKw = (pt == TokenType::KW_VALUE || pt == TokenType::KW_INT ||
                                 pt == TokenType::KW_DOUBLE || pt == TokenType::KW_STRING ||
                                 pt == TokenType::KW_BOOL || pt == TokenType::KW_ARRAY ||
                                 pt == TokenType::KW_CONTAINER || pt == TokenType::KW_MAP ||
                                 pt == TokenType::KW_FUNCTION || pt == TokenType::KW_TYPE);
                bool hasReturnType = false;
                string returnType = "";
                if (isTypeKw || pt == TokenType::IDENTIFIER)
                {
                    // 检查: 如果是 IDENTIFIER，再下两个 token 必须是 IDENTIFIER '(' 才能算 returnType
                    // 如果是类型关键字，下一个 token 必须是 IDENTIFIER (funcName) 然后 '('
                    bool ok = false;
                    if (isTypeKw && peekNext().type == TokenType::IDENTIFIER &&
                        tokens[current + 1 < tokens.size() ? current + 1 : current].type == TokenType::IDENTIFIER)
                    {
                        // 位置 current, current+1=IDENTIFIER, current+2 should be '('
                        int nxt = current + 2;
                        if (nxt < (int)tokens.size() && tokens[nxt].type == TokenType::SEP_LPAREN)
                            ok = true;
                    }
                    else if (pt == TokenType::IDENTIFIER)
                    {
                        // 情况 A：这是 returnType + funcName '(' → 需要 current+1 IDENTIFIER, current+2 '('
                        // 情况 B：这就是 funcName + '(' → current+1 == '(' （旧格式）
                        int nxt1 = current + 1;
                        int nxt2 = current + 2;
                        if (nxt1 < (int)tokens.size() && tokens[nxt1].type == TokenType::SEP_LPAREN)
                        {
                            // 情况 B：不消费 returnType（没返回类型）
                        }
                        else if (nxt2 < (int)tokens.size() &&
                                 tokens[nxt1].type == TokenType::IDENTIFIER &&
                                 tokens[nxt2].type == TokenType::SEP_LPAREN)
                        {
                            // 情况 A：消费 current 作为 returnType
                            ok = true;
                        }
                    }

                    if (isTypeKw)
                    {
                        if (ok)
                        {
                            // 使用 KW 自身的 token 文本作为 returnType 的字符串
                            returnType = advance().lexeme;
                            hasReturnType = true;
                        }
                        else
                        {
                            // 它是语句开头的类型前缀（例如 value x = ...），不是函数定义
                            current--; // 回退 returnType token
                            break;
                        }
                    }
                    else if (ok && pt == TokenType::IDENTIFIER)
                    {
                        returnType = advance().lexeme;
                        hasReturnType = true;
                    }
                }

                // 接下来必须是 IDENTIFIER (funcName) + '('
                if (peek().type == TokenType::IDENTIFIER && peekNext().type == TokenType::SEP_LPAREN)
                {
                    string funcName = advance().lexeme;
                    consume(TokenType::SEP_LPAREN, "Expected '('");
                    auto func = make_unique<FuncDef>();
                    func->name = funcName;
                    func->returnType = returnType;

                    if (!match(TokenType::SEP_RPAREN))
                    {
                        while (!isAtEnd() && peek().type != TokenType::SEP_RPAREN)
                        {
                            // 参数: [paramType] paramName（兼容单名和 type+name 两种写法）
                            // paramType 可以是类型关键字或 IDENTIFIER
                            Token first = peek();
                            string pType, pName;
                            auto isTypeKwFn = [](TokenType t) -> bool {
                                return (t == TokenType::KW_VALUE || t == TokenType::KW_INT ||
                                        t == TokenType::KW_DOUBLE || t == TokenType::KW_STRING ||
                                        t == TokenType::KW_BOOL || t == TokenType::KW_ARRAY ||
                                        t == TokenType::KW_CONTAINER || t == TokenType::KW_MAP ||
                                        t == TokenType::KW_FUNCTION || t == TokenType::KW_TYPE);
                            };
                            bool firstIsType = (first.type == TokenType::IDENTIFIER) || isTypeKwFn(first.type);
                            bool secondIsName =
                                (peekNext().type == TokenType::IDENTIFIER);
                            if (firstIsType && secondIsName)
                            {
                                pType = advance().lexeme;
                                pName = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                            }
                            else if (first.type == TokenType::IDENTIFIER)
                            {
                                pName = advance().lexeme;
                            }
                            else
                            {
                                pName = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                            }
                            func->params.push_back({pName, pType});
                            if (!match(TokenType::SEP_COMMA))
                                break;
                        }
                    }
                    consume(TokenType::SEP_RPAREN, "Expected ')'");
                    consume(TokenType::SEP_LBRACE, "Expected '{'");
                    while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
                    {
                        func->body.push_back(parseStatement());
                    }
                    consume(TokenType::SEP_RBRACE, "Expected '}'");
                    script->functions.push_back(move(func));
                    continue;
                }
                else if (hasReturnType)
                {
                    // 有 returnType 但后面不是函数调用：回退 returnType
                    current--;
                }
            }
            // ===== 4. 普通语句（变量声明等） =====
            if (peek().type != TokenType::SEP_RBRACE)
            {
                parseStatement();
                continue;
            }
            // ===== 5. 未知内容，跳过 =====
            advance();
        }
        consume(TokenType::SEP_RBRACE, "Expected '}'");
        if (ast.paper)
        {
            // xxx.script { ... } 块：脚本属于某个 paper，存到 ast.paper->script
            ast.paper->script = move(script);
        }
        else if (ast.script && !ast.script->functions.empty())
        {
            // 顶层脚本：之前已通过 typename T; 等方式声明了顶层函数，需要合并而不是覆盖
            for (auto &f : script->functions)
                ast.script->functions.push_back(move(f));
            for (auto &eh : script->eventHandlers)
                ast.script->eventHandlers.push_back(move(eh));
        }
        else
        {
            // 普通顶层 script 块
            ast.script = move(script);
        }
    }

    // ===== 类定义解析 =====
    // 语法: class Name { value field; Type method() { ... } Name(params) { ... } }
    void Parser::parseClass(AST &ast)
    {
        string className = consume(TokenType::IDENTIFIER, "Expected class name").lexeme;
        consume(TokenType::SEP_LBRACE, "Expected '{' after class name");
        auto cls = make_unique<ClassDef>();
        cls->name = className;

        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
        {
            Token t = peek();

            // 构造函数: ClassName(params) { body }
            if (t.type == TokenType::IDENTIFIER && t.lexeme == className &&
                peekNext().type == TokenType::SEP_LPAREN)
            {
                advance(); // 消费类名
                auto ctor = make_unique<ClassMethod>();
                ctor->name = className;
                ctor->isConstructor = true;
                consume(TokenType::SEP_LPAREN, "Expected '('");
                if (!match(TokenType::SEP_RPAREN))
                {
                    do
                    {
                        string pname = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                        ctor->params.push_back({"", pname});
                    } while (match(TokenType::SEP_COMMA));
                    consume(TokenType::SEP_RPAREN, "Expected ')'");
                }
                consume(TokenType::SEP_LBRACE, "Expected '{'");
                while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
                    ctor->body.push_back(parseStatement());
                consume(TokenType::SEP_RBRACE, "Expected '}'");
                cls->methods.push_back(move(ctor));
                continue;
            }

            // 类型开头：成员变量或方法
            // 类型可以是 keyword(value/int/...) 或 IDENTIFIER(void/自定义类型)
            bool isType = (t.type == TokenType::KW_VALUE || t.type == TokenType::KW_INT ||
                           t.type == TokenType::KW_DOUBLE || t.type == TokenType::KW_STRING ||
                           t.type == TokenType::KW_BOOL || t.type == TokenType::KW_ARRAY ||
                           t.type == TokenType::KW_CONTAINER || t.type == TokenType::KW_MAP ||
                           t.type == TokenType::KW_FUNCTION || t.type == TokenType::KW_TYPE ||
                           t.type == TokenType::KW_VOID ||
                           t.type == TokenType::IDENTIFIER);
            if (!isType)
            {
                advance();
                continue;
            }

            string type = advance().lexeme;
            // 泛型类型 array<int>
            if (match(TokenType::OP_LT))
            {
                int depth = 1;
                while (!isAtEnd() && depth > 0)
                {
                    if (peek().type == TokenType::OP_LT)
                        depth++;
                    else if (peek().type == TokenType::OP_GT)
                        depth--;
                    advance();
                }
            }
            string firstName = consume(TokenType::IDENTIFIER, "Expected name").lexeme;

            if (peek().type == TokenType::SEP_SEMICOLON || peek().type == TokenType::SEP_COMMA)
            {
                // 成员变量: type name (, name)* ;
                cls->fields.push_back({type, firstName});
                while (match(TokenType::SEP_COMMA))
                {
                    string n = consume(TokenType::IDENTIFIER, "Expected field name").lexeme;
                    cls->fields.push_back({type, n});
                }
                consume(TokenType::SEP_SEMICOLON, "Expected ';'");
            }
            else
            {
                // 方法: returnType name (params)? { body }
                auto method = make_unique<ClassMethod>();
                method->name = firstName;
                method->returnType = type;
                // 可选参数列表
                if (match(TokenType::SEP_LPAREN))
                {
                    if (!match(TokenType::SEP_RPAREN))
                    {
                        do
                        {
                            // 参数: type name 或 name（无类型）
                            string ptype = "", pname;
                            Token p1 = peek();
                            bool p1IsTypeKw = (p1.type == TokenType::KW_VALUE || p1.type == TokenType::KW_INT ||
                                               p1.type == TokenType::KW_DOUBLE || p1.type == TokenType::KW_STRING ||
                                               p1.type == TokenType::KW_BOOL || p1.type == TokenType::KW_ARRAY ||
                                               p1.type == TokenType::KW_CONTAINER || p1.type == TokenType::KW_MAP ||
                                               p1.type == TokenType::KW_FUNCTION || p1.type == TokenType::KW_TYPE);
                            if (p1IsTypeKw)
                            {
                                ptype = advance().lexeme;
                                if (match(TokenType::OP_LT))
                                {
                                    int depth = 1;
                                    while (!isAtEnd() && depth > 0)
                                    {
                                        if (peek().type == TokenType::OP_LT)
                                            depth++;
                                        else if (peek().type == TokenType::OP_GT)
                                            depth--;
                                        advance();
                                    }
                                }
                                pname = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                            }
                            else
                            {
                                pname = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                            }
                            method->params.push_back({ptype, pname});
                        } while (match(TokenType::SEP_COMMA));
                        consume(TokenType::SEP_RPAREN, "Expected ')'");
                    }
                }
                consume(TokenType::SEP_LBRACE, "Expected '{'");
                while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
                    method->body.push_back(parseStatement());
                consume(TokenType::SEP_RBRACE, "Expected '}'");
                cls->methods.push_back(move(method));
            }
        }
        consume(TokenType::SEP_RBRACE, "Expected '}'");
        ast.classes.push_back(move(cls));
    }

    void Parser::parseAble(AST &ast)
    {
        AbleDef able;
        able.name = consume(TokenType::IDENTIFIER, "Expected able name").lexeme;
        consume(TokenType::SEP_LBRACE, "Expected '{'");
        while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
        {
            auto method = make_unique<ClassMethod>();
            // 返回类型
            Token t = peek();
            bool isTypeKw = (t.type == TokenType::KW_VOID || t.type == TokenType::KW_VALUE || t.type == TokenType::KW_INT ||
                             t.type == TokenType::KW_DOUBLE || t.type == TokenType::KW_STRING || t.type == TokenType::KW_BOOL ||
                             t.type == TokenType::KW_ARRAY || t.type == TokenType::KW_CONTAINER || t.type == TokenType::KW_MAP ||
                             t.type == TokenType::KW_FUNCTION || t.type == TokenType::KW_TYPE ||
                             t.type == TokenType::IDENTIFIER);
            if (t.type == TokenType::KW_VOID)
            {
                method->returnType = advance().lexeme; // "void"
            }
            else if (isTypeKw)
            {
                method->returnType = advance().lexeme;
            }
            // 方法名
            method->name = consume(TokenType::IDENTIFIER, "Expected method name in able").lexeme;
            // 参数
            consume(TokenType::SEP_LPAREN, "Expected '('");
            if (!match(TokenType::SEP_RPAREN))
            {
                while (!isAtEnd() && peek().type != TokenType::SEP_RPAREN)
                {
                    string ptype = "", pname;
                    Token p1 = peek();
                    bool p1IsTypeKw = (p1.type == TokenType::KW_VALUE || p1.type == TokenType::KW_INT ||
                                       p1.type == TokenType::KW_DOUBLE || p1.type == TokenType::KW_STRING ||
                                       p1.type == TokenType::KW_BOOL || p1.type == TokenType::KW_ARRAY ||
                                       p1.type == TokenType::KW_CONTAINER || p1.type == TokenType::KW_MAP ||
                                       p1.type == TokenType::KW_FUNCTION || p1.type == TokenType::KW_TYPE);
                    if (p1IsTypeKw)
                    {
                        ptype = advance().lexeme;
                        pname = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                    }
                    else
                    {
                        pname = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                    }
                    method->params.push_back({pname, ptype});
                    if (!match(TokenType::SEP_COMMA))
                        break;
                }
                consume(TokenType::SEP_RPAREN, "Expected ')'");
            }
            consume(TokenType::SEP_SEMICOLON, "Expected ';' after able method declaration");
            able.methods.push_back(move(method));
        }
        consume(TokenType::SEP_RBRACE, "Expected '}'");
        ast.abledefs.push_back(move(able));
    }

    unique_ptr<AST> Parser::parse()
    {
        auto ast = make_unique<AST>();

        int lineCount = 0;
        while (!isAtEnd())
        {
            lineCount++;
            // ===== typename T; 泛型参数声明 =====
            if (match(TokenType::KW_TYPENAME))
            {
                string tn = consume(TokenType::IDENTIFIER, "Expected typename name").lexeme;
                consume(TokenType::SEP_SEMICOLON, "Expected ';' after typename declaration");
                ast->typenames.push_back(tn);
                continue;
            }

            if (match(TokenType::KW_IMPORT))
            {
                parseImport(*ast);
                continue;
            }
            if (match(TokenType::KW_USING))
            {
                parseUsing(*ast);
                continue;
            }
            if (match(TokenType::KW_CLASS))
            {
                parseClass(*ast);
                continue;
            }
            if (match(TokenType::KW_ABLE))
            {
                parseAble(*ast);
                continue;
            }
            if (match(TokenType::KW_PAPER))
            {
                parsePaper(*ast);
                continue;
            }

            // ===== 顶层函数定义（含泛型）： [returnType] funcName(params) { body } =====
            // 用于: T max(T a, T b) { return a > b ? a : b; } 之类
            {
                TokenType pt = peek().type;
                bool isTypeKw = (pt == TokenType::KW_VALUE || pt == TokenType::KW_INT ||
                                 pt == TokenType::KW_DOUBLE || pt == TokenType::KW_STRING ||
                                 pt == TokenType::KW_BOOL || pt == TokenType::KW_ARRAY ||
                                 pt == TokenType::KW_CONTAINER || pt == TokenType::KW_MAP ||
                                 pt == TokenType::KW_FUNCTION || pt == TokenType::KW_TYPE);
                bool hasReturnType = false;
                string returnType = "";
                if (isTypeKw || pt == TokenType::IDENTIFIER)
                {
                    bool ok = false;
                    if (isTypeKw && peekNext().type == TokenType::IDENTIFIER)
                    {
                        int nxt = current + 2;
                        if (nxt < (int)tokens.size() && tokens[nxt].type == TokenType::SEP_LPAREN)
                            ok = true;
                    }
                    else if (pt == TokenType::IDENTIFIER)
                    {
                        int nxt1 = current + 1;
                        int nxt2 = current + 2;
                        if (nxt2 < (int)tokens.size() &&
                            tokens[nxt1].type == TokenType::IDENTIFIER &&
                            tokens[nxt2].type == TokenType::SEP_LPAREN)
                        {
                            ok = true;
                        }
                    }
                    if (isTypeKw)
                    {
                        if (ok)
                        {
                            returnType = advance().lexeme;
                            hasReturnType = true;
                        }
                        else
                        {
                            // 不是函数定义，回退并让后面处理
                            current--; // 回退 returnType token
                            break;
                        }
                    }
                    else if (ok && pt == TokenType::IDENTIFIER)
                    {
                        returnType = advance().lexeme;
                        hasReturnType = true;
                    }
                }

                if (peek().type == TokenType::IDENTIFIER && peekNext().type == TokenType::SEP_LPAREN)
                {
                    string funcName = advance().lexeme;
                    consume(TokenType::SEP_LPAREN, "Expected '('");
                    auto func = make_unique<FuncDef>();
                    func->name = funcName;
                    func->returnType = returnType;

                    if (!match(TokenType::SEP_RPAREN))
                    {
                        while (!isAtEnd() && peek().type != TokenType::SEP_RPAREN)
                        {
                            Token first = peek();
                            string pType, pName;
                            auto isTypeKwFn = [](TokenType t) -> bool {
                                return (t == TokenType::KW_VALUE || t == TokenType::KW_INT ||
                                        t == TokenType::KW_DOUBLE || t == TokenType::KW_STRING ||
                                        t == TokenType::KW_BOOL || t == TokenType::KW_ARRAY ||
                                        t == TokenType::KW_CONTAINER || t == TokenType::KW_MAP ||
                                        t == TokenType::KW_FUNCTION || t == TokenType::KW_TYPE);
                            };
                            bool firstIsType = (first.type == TokenType::IDENTIFIER) || isTypeKwFn(first.type);
                            bool secondIsName = (peekNext().type == TokenType::IDENTIFIER);
                            if (firstIsType && secondIsName)
                            {
                                pType = advance().lexeme;
                                pName = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                            }
                            else if (first.type == TokenType::IDENTIFIER)
                            {
                                pName = advance().lexeme;
                            }
                            else
                            {
                                pName = consume(TokenType::IDENTIFIER, "Expected param name").lexeme;
                            }
                            func->params.push_back({pName, pType});
                            if (!match(TokenType::SEP_COMMA))
                                break;
                        }
                    }
                    consume(TokenType::SEP_RPAREN, "Expected ')'");
                    consume(TokenType::SEP_LBRACE, "Expected '{'");
                    while (!isAtEnd() && peek().type != TokenType::SEP_RBRACE)
                    {
                        func->body.push_back(parseStatement());
                    }
                    consume(TokenType::SEP_RBRACE, "Expected '}'");

                    if (!ast->script)
                    {
                        ast->script = make_unique<Script>();
                        ast->script->owner = "";
                    }
                    ast->script->functions.push_back(move(func));
                    continue;
                }
                else if (hasReturnType)
                {
                    current--; // 回退 returnType
                }
            }
            // 函数解析失败，继续处理 xxx.script { ... } 或其他标识符
            if (match(TokenType::IDENTIFIER))
            {
                string name = tokens[current - 1].lexeme;
                if (match(TokenType::OP_DOT) && match(TokenType::KW_SCRIPT))
                {
                    parseScript(*ast);
                    continue;
                }
                continue;
            }
            advance();
        }

        return ast;
    }

} // namespace Paper6