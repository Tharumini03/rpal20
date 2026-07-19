#include "AST.h"
#include <iostream>

// Re-escape control characters that readString() unescaped, so string
// literals print back as their original source text (e.g. an actual
// newline byte prints as the two characters '\' 'n').
static std::string escapeForPrint(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '\n': out += "\\n";  break;
            case '\t': out += "\\t";  break;
            case '\\': out += "\\\\"; break;
            case '\'': out += "\\'";  break;
            default:   out += c;
        }
    }
    return out;
}

void printAST(const std::shared_ptr<ASTNode>& node, int depth) {
    if (!node) return;

    // Print dots for indentation: each level
    std::string indent(depth, '.');

    // Print the node label (and value for leaves)
    if (node->label == "<IDENTIFIER>") {
        std::cout << indent << "<ID:" << node->value << ">\n";
    } else if (node->label == "<INTEGER>") {
        std::cout << indent << "<INT:" << node->value << ">\n";
    } else if (node->label == "<STRING>") {
        std::cout << indent << "<STR:'" << escapeForPrint(node->value) << "'>\n";
    } else if (node->label == "nil") {
        std::cout << indent << "<nil>\n";
    } else if (!node->value.empty()) {
        std::cout << indent << node->label << "(" << node->value << ")\n";
    } else {
        std::cout << indent << node->label << "\n";
    }

    // Recursively print children
    for (const auto& child : node->children) {
        printAST(child, depth + 1);
    }
}
