// include/lexer/lexer.hpp
// Paper6 — 词法分析器

#ifndef PAPER6_LEXER_HPP
#define PAPER6_LEXER_HPP

#include "../core/common.hpp"
#include "../core/token.hpp"
#include "../core/value.hpp"

namespace Paper6 {

class Lexer {
private:
    string source;
    size_t pos;
    int line, col;
    map<string, TokenType> keywords;

    void initKeywords();

    char peek() const;
    char peekNext() const;
    void advance();
    void skipWhitespace();
    void skipComment();

    Token readIdentifier();
    Token readNumber();
    Token readString();
    Token readChar();
    Token readColor();
    Token readOperator();

public:
    Lexer(const string& src);
    vector<Token> tokenize();
};

} // namespace Paper6

#endif