#include "lexer.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

//  helpers
bool Lexer::isLetter(char c)       { return (c>='A'&&c<='Z')||(c>='a'&&c<='z'); }
bool Lexer::isDigit(char c)        { return c>='0'&&c<='9'; }
bool Lexer::isOperatorChar(char c) {
    static const std::string ops="+-*<>&.@/:=~|$!#%^_[]{}\"?";
    return ops.find(c)!=std::string::npos && c!='_';
}

char Lexer::peek(int offset) const {
    size_t idx=pos+(size_t)offset;
    return idx<source.size() ? source[idx] : '\0';
}
char Lexer::advance() {
    return pos<source.size() ? source[pos++] : '\0';
}

// constructor: read whole file 
Lexer::Lexer(const std::string& filename) {
    std::ifstream f(filename);
    if(!f.is_open()) throw std::runtime_error("Cannot open file: "+filename);
    source.assign(std::istreambuf_iterator<char>(f),
                  std::istreambuf_iterator<char>());
}

// skip whitespace and // comments 
void Lexer::skipSpacesAndComments() {
    while(pos<source.size()) {
        char c=peek();
        if(c==' '||c=='\t'||c=='\n'||c=='\r') { advance(); continue; }
        if(c=='/'&&peek(1)=='/') {
            while(pos<source.size()&&peek()!='\n') advance();
            continue;
        }
        break;
    }
}

// ── token readers ─────────────────────────────────────────────────────────────
Token Lexer::readIdentifier() {
    std::string s;
    while(pos<source.size()&&(isLetter(peek())||isDigit(peek())||peek()=='_'))
        s+=advance();
    return Token(TokenType::IDENTIFIER, s);
}

Token Lexer::readInteger() {
    std::string s;
    while(pos<source.size()&&isDigit(peek())) s+=advance();
    return Token(TokenType::INTEGER, s);
}

Token Lexer::readString() {
    std::string s;
    advance(); // consume opening '
    while(pos<source.size()) {
        char c=peek();
        if(c=='\'') { advance(); break; }
        if(c=='\\') {
            advance();
            char e=advance();
            if(e=='t')       s+='\t';
            else if(e=='n')  s+='\n';
            else if(e=='\\') s+='\\';
            else if(e=='\'') s+='\'';
            else { s+='\\'; s+=e; }
        } else {
            s+=advance();
        }
    }
    return Token(TokenType::STRING, s);
}

Token Lexer::readOperator() {
    std::string s;
    while(pos<source.size()&&isOperatorChar(peek())) s+=advance();
    return Token(TokenType::OPERATOR, s);
}

// ── main tokenize ─────────────────────────────────────────────────────────────
std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while(true) {
        skipSpacesAndComments();
        if(pos>=source.size()) break;
        char c=peek();
        if(isLetter(c))         tokens.push_back(readIdentifier());
        else if(isDigit(c))     tokens.push_back(readInteger());
        else if(c=='\'')        tokens.push_back(readString());
        else if(c=='(')  { advance(); tokens.push_back(Token(TokenType::LPAREN,    "(")); }
        else if(c==')')  { advance(); tokens.push_back(Token(TokenType::RPAREN,    ")")); }
        else if(c==';')  { advance(); tokens.push_back(Token(TokenType::SEMICOLON, ";")); }
        else if(c==',')  { advance(); tokens.push_back(Token(TokenType::COMMA,     ",")); }
        else if(isOperatorChar(c)) tokens.push_back(readOperator());
        else throw std::runtime_error(std::string("Unknown character: ")+c+
                 " (ASCII "+std::to_string((int)c)+")");
    }
    tokens.push_back(Token(TokenType::END_OF_FILE, "EOF"));
    return tokens;
}