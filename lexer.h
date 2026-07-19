#pragma once
#include <string>
#include <vector>

// Token types 
enum class TokenType {
    IDENTIFIER,
    INTEGER,
    STRING,
    OPERATOR,
    LPAREN,
    RPAREN,
    SEMICOLON,
    COMMA,
    END_OF_FILE
};

struct Token {
    TokenType   type;
    std::string value;
    Token(TokenType t, std::string v) : type(t), value(std::move(v)) {}
};

// Lexer 
class Lexer {
public:
    explicit Lexer(const std::string& filename);
    std::vector<Token> tokenize();

private:
    std::string source;
    size_t      pos = 0;

    char peek(int offset = 0) const;
    char advance();
    void skipSpacesAndComments();

    Token readIdentifier();
    Token readInteger();
    Token readString();
    Token readOperator();

    static bool isLetter(char c);
    static bool isDigit(char c);
    static bool isOperatorChar(char c);
};