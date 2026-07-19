#pragma once
#include "lexer.h"
#include "AST.h"
#include <vector>
#include <memory>

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    std::shared_ptr<ASTNode> parse();   // entry point → E

private:
    std::vector<Token> tokens;
    size_t pos = 0;

    // ── token navigation ──────────────────────────────────────────────────────
    const Token& cur() const;
    const Token& peek(int offset=1) const;
    Token consume();
    Token expect(TokenType t, const std::string& val="");
    bool  check(TokenType t, const std::string& val="") const;

    // ── RPAL keywords that should NOT be treated as identifiers in Rn/Vb ──────
    bool isKeyword(const std::string& v) const;

    // ── grammar productions (one function per non-terminal) ──────────────────
    std::shared_ptr<ASTNode> parseE();
    std::shared_ptr<ASTNode> parseEw();
    std::shared_ptr<ASTNode> parseT();
    std::shared_ptr<ASTNode> parseTa();
    std::shared_ptr<ASTNode> parseTc();
    std::shared_ptr<ASTNode> parseB();
    std::shared_ptr<ASTNode> parseBt();
    std::shared_ptr<ASTNode> parseBs();
    std::shared_ptr<ASTNode> parseBp();
    std::shared_ptr<ASTNode> parseA();
    std::shared_ptr<ASTNode> parseAt();
    std::shared_ptr<ASTNode> parseAf();
    std::shared_ptr<ASTNode> parseAp();
    std::shared_ptr<ASTNode> parseR();
    std::shared_ptr<ASTNode> parseRn();

    std::shared_ptr<ASTNode> parseD();
    std::shared_ptr<ASTNode> parseDa();
    std::shared_ptr<ASTNode> parseDr();
    std::shared_ptr<ASTNode> parseDb();
    std::shared_ptr<ASTNode> parseVb();
    std::shared_ptr<ASTNode> parseVl();

    // ── helpers ───────────────────────────────────────────────────────────────
    // Returns true if current token can start an Rn (used to detect 'gamma')
    bool canStartRn() const;
    // Returns true if current token can start a Vb
    bool canStartVb() const;
};