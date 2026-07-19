#include <iostream>
#include "lexer.h"
#include "parser.h"
#include "standardizer.h"
#include "CSE.h"

int main(int argc, char* argv[]) {
    bool showAst = false;
    std::string filename;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-ast") showAst = true;
        else filename = arg;
    }
    if (filename.empty()) {
        std::cerr << "Usage: ./rpal20 [-ast] <filename>\n";
        return 1;
    }
    try {
        // Phase 1: Lex
        Lexer lexer(filename);
        auto tokens = lexer.tokenize();

        // Phase 2: Parse → AST
        Parser parser(tokens);
        auto ast = parser.parse();

        if (showAst) {
            printAST(ast);
            return 0;
        }

        // Phase 3: Standardize → ST
        Standardizer std;
        auto st = std.standardize(ast);

        // Phase 4: Evaluate
        CSEMachine cse;
        cse.evaluate(st);

    } catch(const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}