#pragma once
#include "AST.h"
#include <memory>

// Converts an AST into a Standardized Tree (ST) by applying the
// RPAL standardization rules recursively.
class Standardizer {
public:
    std::shared_ptr<ASTNode> standardize(std::shared_ptr<ASTNode> node);
};