#pragma once
#include <string>
#include <vector>
#include <memory>
#include <iostream>

// ── AST node ──────────────────────────────────────────────────────────────────
// label  : node type, e.g. "let", "gamma", "<IDENTIFIER>", "<INTEGER>" …
// value  : only set for leaf nodes (the token's text content)
// children : sub-trees (left to right)
struct ASTNode {
    std::string                          label;
    std::string                          value;
    std::vector<std::shared_ptr<ASTNode>> children;

    explicit ASTNode(const std::string& lbl)                        : label(lbl)           {}
    ASTNode(const std::string& lbl, const std::string& val)         : label(lbl),value(val){}

    void addChild(std::shared_ptr<ASTNode> c) {
        children.push_back(std::move(c));
    }
};

// Print the AST indented with dots (depth dots per level)
void printAST(const std::shared_ptr<ASTNode>& node, int depth=0);