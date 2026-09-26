// include/core/token.hpp
// Paper6 — Token 定义

#ifndef PAPER6_TOKEN_HPP
#define PAPER6_TOKEN_HPP

#include "value.hpp"
#include "common.hpp"

namespace Paper6 {

enum class TokenType {
    // 关键字
    KW_PAPER, KW_SCRIPT, KW_CLASS, KW_TYPENAME,
    KW_VALUE, KW_INT, KW_DOUBLE, KW_STRING, KW_BOOL,
    KW_ARRAY, KW_CONTAINER, KW_MAP,
    KW_FUNCTION, KW_MACRO, KW_POINTER,
    KW_IMPORT, KW_USING,
    KW_ON, KW_IS,
    KW_RETURN, KW_IF, KW_ELSE, KW_FOR, KW_WHILE,
    KW_IN, KW_WHERE,
    KW_TRY, KW_CATCH, KW_THROW,
    KW_PRIVATE, KW_PUBLIC,
    KW_TRUE, KW_FALSE, KW_NULL,
    KW_CPP,
    KW_TYPE,
    KW_DEFER, KW_EXPECT, KW_THEREBE, KW_HAVE, KW_WHEN, KW_ABLE, KW_FILE,
    KW_VOID,

    IDENTIFIER,

    LIT_INT, LIT_FLOAT, LIT_STRING, LIT_CHAR, LIT_COLOR,

    OP_ASSIGN, OP_PLUS, OP_MINUS, OP_MUL, OP_DIV, OP_MOD,
    OP_EQ, OP_NEQ, OP_LT, OP_GT, OP_LE, OP_GE,
    OP_AND, OP_OR, OP_NOT,
    OP_DOT, OP_RANGE, OP_QUESTION, OP_ARROW,

    SEP_LBRACE, SEP_RBRACE,
    SEP_LPAREN, SEP_RPAREN,
    SEP_LBRACKET, SEP_RBRACKET,
    SEP_SEMICOLON, SEP_COMMA, SEP_COLON,

    END_OF_FILE, UNKNOWN
};

struct Token {
    TokenType type;
    string lexeme;
    int line;
    int column;
    Value literalValue;

    Token();
    Token(TokenType t, const string& lex, int l, int c);
};

} // namespace Paper6

#endif