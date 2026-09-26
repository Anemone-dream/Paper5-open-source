// include/lexer/lexer.cpp
// Paper6 — 词法分析器实现

#include "lexer.hpp"
#include "../../parameter/TypeSet.hpp"

namespace Paper6
{

    Lexer::Lexer(const string &src)
        : source(src), pos(0), line(1), col(1)
    {
        initKeywords();
    }

    void Lexer::initKeywords()
    {
        // 先加载 TypeSet.hpp 里的标准类型（color 等），统一映射为 KW_TYPE
        for (const auto &type : standardTypes)
        {
            keywords[type] = TokenType::KW_TYPE;
        }

        // 再覆写 Paper6 的关键字（这些覆盖 standardTypes 里的同名项，确保 int/bool/string/value/double/array 等作为真正的关键字）
        keywords["paper"] = TokenType::KW_PAPER;
        keywords["script"] = TokenType::KW_SCRIPT;
        keywords["class"] = TokenType::KW_CLASS;
        keywords["typename"] = TokenType::KW_TYPENAME;
        keywords["value"] = TokenType::KW_VALUE;
        keywords["int"] = TokenType::KW_INT;
        keywords["double"] = TokenType::KW_DOUBLE;
        keywords["string"] = TokenType::KW_STRING;
        keywords["bool"] = TokenType::KW_BOOL;
        keywords["array"] = TokenType::KW_ARRAY;
        keywords["container"] = TokenType::KW_CONTAINER;
        keywords["map"] = TokenType::KW_MAP;
        keywords["function"] = TokenType::KW_FUNCTION;
        keywords["macro"] = TokenType::KW_MACRO;
        keywords["pointer"] = TokenType::KW_POINTER;
        keywords["import"] = TokenType::KW_IMPORT;
        keywords["using"] = TokenType::KW_USING;
        keywords["on"] = TokenType::KW_ON;
        keywords["is"] = TokenType::KW_IS;
        keywords["return"] = TokenType::KW_RETURN;
        keywords["if"] = TokenType::KW_IF;
        keywords["else"] = TokenType::KW_ELSE;
        keywords["for"] = TokenType::KW_FOR;
        keywords["while"] = TokenType::KW_WHILE;
        keywords["in"] = TokenType::KW_IN;
        keywords["where"] = TokenType::KW_WHERE;
        keywords["try"] = TokenType::KW_TRY;
        keywords["catch"] = TokenType::KW_CATCH;
        keywords["throw"] = TokenType::KW_THROW;
        keywords["private"] = TokenType::KW_PRIVATE;
        keywords["public"] = TokenType::KW_PUBLIC;
        keywords["true"] = TokenType::KW_TRUE;
        keywords["false"] = TokenType::KW_FALSE;
        keywords["null"] = TokenType::KW_NULL;
        keywords["cpp"] = TokenType::KW_CPP;
        keywords["type"] = TokenType::KW_TYPE;
        keywords["defer"] = TokenType::KW_DEFER;
        keywords["expect"] = TokenType::KW_EXPECT;
        keywords["therebe"] = TokenType::KW_THEREBE;
        keywords["have"] = TokenType::KW_HAVE;
        keywords["when"] = TokenType::KW_WHEN;
        keywords["able"] = TokenType::KW_ABLE;
        keywords["file"] = TokenType::KW_FILE;
        keywords["void"] = TokenType::KW_VOID;
    }

    char Lexer::peek() const
    {
        return pos < source.size() ? source[pos] : '\0';
    }

    char Lexer::peekNext() const
    {
        return pos + 1 < source.size() ? source[pos + 1] : '\0';
    }

    void Lexer::advance()
    {
        if (pos < source.size())
        {
            if (source[pos] == '\n')
            {
                line++;
                col = 1;
            }
            else
            {
                col++;
            }
            pos++;
        }
    }

    void Lexer::skipWhitespace()
    {
        while (isspace(peek()))
            advance();
    }

    void Lexer::skipComment()
    {
        if (peek() == '/' && peekNext() == '/')
        {
            while (peek() != '\n' && peek() != '\0')
                advance();
        }
        else if (peek() == '/' && peekNext() == '*')
        {
            advance();
            advance();
            while (!(peek() == '*' && peekNext() == '/') && peek() != '\0')
                advance();
            advance();
            advance();
        }
    }

    Token Lexer::readIdentifier()
    {
        string lex;
        int startLine = line, startCol = col;
        while (isalnum(peek()) || peek() == '_')
        {
            lex += peek();
            advance();
        }
        auto it = keywords.find(lex);
        if (it != keywords.end())
        {
            return Token(it->second, lex, startLine, startCol);
        }
        return Token(TokenType::IDENTIFIER, lex, startLine, startCol);
    }

    Token Lexer::readNumber()
    {
        string lex;
        int startLine = line, startCol = col;
        bool isFloat = false;
        while (isdigit(peek()) || (peek() == '.' && !isFloat && isdigit(peekNext())))
        {
            if (peek() == '.')
                isFloat = true;
            lex += peek();
            advance();
        }
        Token tok = isFloat
                        ? Token(TokenType::LIT_FLOAT, lex, startLine, startCol)
                        : Token(TokenType::LIT_INT, lex, startLine, startCol);
        if (isFloat)
        {
            tok.literalValue = Value(stod(lex));
        }
        else
        {
            tok.literalValue = Value(stoi(lex));
        }
        return tok;
    }

    Token Lexer::readString()
    {
        string lex;
        int startLine = line, startCol = col;
        char quote = peek();
        advance(); // consume opening quote
        while (peek() != quote && peek() != '\0')
        {
            if (peek() == '\\')
            {
                advance();
                switch (peek())
                {
                case 'n':
                    lex += '\n';
                    break;
                case 't':
                    lex += '\t';
                    break;
                case 'r':
                    lex += '\r';
                    break;
                case '\\':
                    lex += '\\';
                    break;
                case '"':
                    lex += '"';
                    break;
                case '\'':
                    lex += '\'';
                    break;
                case 'u':
                {
                    // \uXXXX Unicode 转义
                    advance(); // consume 'u'
                    std::string hex;
                    for (int i = 0; i < 4 && isxdigit(peek()); i++)
                    {
                        hex += peek();
                        advance();
                    }
                    if (hex.size() == 4)
                    {
                        unsigned int cp = (unsigned int)std::strtoul(hex.c_str(), nullptr, 16);
                        // UTF-8 编码
                        if (cp < 0x80)
                        {
                            lex += (char)cp;
                        }
                        else if (cp < 0x800)
                        {
                            lex += (char)(0xC0 | (cp >> 6));
                            lex += (char)(0x80 | (cp & 0x3F));
                        }
                        else
                        {
                            lex += (char)(0xE0 | (cp >> 12));
                            lex += (char)(0x80 | ((cp >> 6) & 0x3F));
                            lex += (char)(0x80 | (cp & 0x3F));
                        }
                    }
                    else
                    {
                        // 无效转义，原样保留
                        lex += '\\';
                        lex += 'u';
                        lex += hex;
                    }
                    break;
                }
                default:
                    lex += peek();
                    break;
                }
                advance();
            }
            else
            {
                lex += peek();
                advance();
            }
        }
        if (peek() == '\0')
        {
            printf("Error: Unterminated string literal at line %d, col %d\n", startLine, startCol);
        }
        else if (peek() == quote)
        {
            advance(); // consume closing quote
        }
        Token tok(TokenType::LIT_STRING, lex, startLine, startCol);
        tok.literalValue = Value(lex);
        return tok;
    }

    Token Lexer::readChar()
    {
        int startLine = line, startCol = col;
        advance(); // consume opening quote
        if (peek() == '\0')
        {
            printf("Error: Unterminated character literal at line %d, col %d\n", startLine, startCol);
            return Token(TokenType::LIT_CHAR, "", startLine, startCol);
        }
        char ch = peek();
        if (ch == '\\')
        {
            advance();
            switch (peek())
            {
            case 'n':
                ch = '\n';
                break;
            case 't':
                ch = '\t';
                break;
            case 'r':
                ch = '\r';
                break;
            case '\\':
                ch = '\\';
                break;
            case '\'':
                ch = '\'';
                break;
            case '"':
                ch = '"';
                break;
            default:
                ch = peek();
                break;
            }
            advance();
        }
        if (peek() == '\'')
            advance(); // consume closing quote
        else if (peek() != '\0')
            printf("Warning: Missing closing quote in char literal at line %d\n", startLine);
        Token tok(TokenType::LIT_CHAR, string(1, ch), startLine, startCol);
        tok.literalValue = Value((int)ch);
        return tok;
    }

    Token Lexer::readColor()
    {
        string lex;
        int startLine = line, startCol = col;
        advance();
        while (isxdigit(peek()))
        {
            lex += peek();
            advance();
        }
        Token tok(TokenType::LIT_COLOR, "#" + lex, startLine, startCol);
        tok.literalValue = Value("#" + lex);
        return tok;
    }

    Token Lexer::readOperator()
    {
        int startLine = line, startCol = col;
        char c = peek();
        advance();

        if (c == '=' && peek() == '=')
        {
            advance();
            return Token(TokenType::OP_EQ, "==", startLine, startCol);
        }
        if (c == '!' && peek() == '=')
        {
            advance();
            return Token(TokenType::OP_NEQ, "!=", startLine, startCol);
        }
        if (c == '<' && peek() == '=')
        {
            advance();
            return Token(TokenType::OP_LE, "<=", startLine, startCol);
        }
        if (c == '>' && peek() == '=')
        {
            advance();
            return Token(TokenType::OP_GE, ">=", startLine, startCol);
        }
        if (c == '&' && peek() == '&')
        {
            advance();
            return Token(TokenType::OP_AND, "&&", startLine, startCol);
        }
        if (c == '|' && peek() == '|')
        {
            advance();
            return Token(TokenType::OP_OR, "||", startLine, startCol);
        }

        switch (c)
        {
        case '=':
            return Token(TokenType::OP_ASSIGN, "=", startLine, startCol);
        case '+':
            return Token(TokenType::OP_PLUS, "+", startLine, startCol);
        case '-':
            if (peek() == '>')
            {
                advance();
                return Token(TokenType::OP_ARROW, "->", startLine, startCol);
            }
            return Token(TokenType::OP_MINUS, "-", startLine, startCol);
        case '*':
            return Token(TokenType::OP_MUL, "*", startLine, startCol);
        case '/':
            return Token(TokenType::OP_DIV, "/", startLine, startCol);
        case '%':
            return Token(TokenType::OP_MOD, "%", startLine, startCol);
        case '!':
            return Token(TokenType::OP_NOT, "!", startLine, startCol);
        case '<':
            return Token(TokenType::OP_LT, "<", startLine, startCol);
        case '>':
            return Token(TokenType::OP_GT, ">", startLine, startCol);
        case '.':
        {
            if (peek() == '.')
            {
                advance();
                return Token(TokenType::OP_RANGE, "..", startLine, startCol);
            }
            return Token(TokenType::OP_DOT, ".", startLine, startCol);
        }
        case '{':
            return Token(TokenType::SEP_LBRACE, "{", startLine, startCol);
        case '}':
            return Token(TokenType::SEP_RBRACE, "}", startLine, startCol);
        case '(':
            return Token(TokenType::SEP_LPAREN, "(", startLine, startCol);
        case ')':
            return Token(TokenType::SEP_RPAREN, ")", startLine, startCol);
        case '[':
            return Token(TokenType::SEP_LBRACKET, "[", startLine, startCol);
        case ']':
            return Token(TokenType::SEP_RBRACKET, "]", startLine, startCol);
        case ';':
            return Token(TokenType::SEP_SEMICOLON, ";", startLine, startCol);
        case ',':
            return Token(TokenType::SEP_COMMA, ",", startLine, startCol);
        case ':':
            return Token(TokenType::SEP_COLON, ":", startLine, startCol);
        case '?':
            return Token(TokenType::OP_QUESTION, "?", startLine, startCol);
        default:
            return Token(TokenType::UNKNOWN, string(1, c), startLine, startCol);
        }
    }

    vector<Token> Lexer::tokenize()
    {
        vector<Token> tokens;
        while (pos < source.size())
        {
            skipWhitespace();
            if (pos >= source.size())
                break;

            char c = peek();

            if (c == '/' && (peekNext() == '/' || peekNext() == '*'))
            {
                skipComment();
                continue;
            }
            if (c == '#')
            {
                tokens.push_back(readColor());
                continue;
            }
            if (c == '"')
            {
                tokens.push_back(readString());
                continue;
            }
            if (c == '\'')
            {
                tokens.push_back(readChar());
                continue;
            }
            if (isdigit(c))
            {
                tokens.push_back(readNumber());
                continue;
            }
            if (isalpha(c) || c == '_')
            {
                tokens.push_back(readIdentifier());
                continue;
            }
            tokens.push_back(readOperator());
        }

        tokens.push_back(Token(TokenType::END_OF_FILE, "", line, col));
        return tokens;
    }

} // namespace Paper6