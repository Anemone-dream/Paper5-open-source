// include/core/token.cpp
// Paper6 — Token 实现

#include "token.hpp"

namespace Paper6 {

Token::Token() : type(TokenType::UNKNOWN), line(0), column(0) {}

Token::Token(TokenType t, const string& lex, int l, int c)
    : type(t), lexeme(lex), line(l), column(c) {}

} // namespace Paper6