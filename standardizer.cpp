#include "standardizer.h"
#include <stdexcept>

// make a node with two children
static std::shared_ptr<ASTNode> makeNode(const std::string& lbl,
                                          std::shared_ptr<ASTNode> left,
                                          std::shared_ptr<ASTNode> right) {
    auto n = std::make_shared<ASTNode>(lbl);
    n->addChild(left);
    n->addChild(right);
    return n;
}

std::shared_ptr<ASTNode> Standardizer::standardize(std::shared_ptr<ASTNode> node) {
    if(!node) return nullptr;

    // Recursively standardize all children first (bottom-up)
    for(auto& ch : node->children) ch = standardize(ch);

    const std::string& lbl = node->label;

    // let x = E1 in E2  ->  gamma(lambda(x, E2), E1) 
    if(lbl == "let") {
        auto eq = node->children[0];   // '=' node
        auto x  = eq->children[0];     // pattern / variable
        auto e1 = eq->children[1];     // bound expression
        auto e2 = node->children[1];   // body

        auto lam = makeNode("lambda", x, e2);
        return makeNode("gamma", lam, e1);
    }

    // where E Dr  ->  gamma(lambda(x, E), E1) 
    if(lbl == "where") {
        auto e  = node->children[0];
        auto eq = node->children[1];   // Dr standardized -> '=' node
        auto x  = eq->children[0];
        auto e1 = eq->children[1];

        auto lam = makeNode("lambda", x, e);
        return makeNode("gamma", lam, e1);
    }

    // function_form: function_form(P, Vb1, ..., Vbn, E)  ->  (P, lambda(Vb1, lambda(Vb2, ... lambda(Vbn, E) ...)))
    if(lbl == "function_form") {
        // children: [name, Vb1, ..., Vbn, E]
        auto name = node->children[0];
        auto e    = node->children.back();
        // Build nested lambdas right-to-left
        auto body = e;
        for(int i=(int)node->children.size()-2; i>=1; --i) {
            body = makeNode("lambda", node->children[i], body);
        }
        return makeNode("=", name, body);
    }

    // lambda with multiple params: lambda(V1, V2, ..., E)  ->  lambda(V1, lambda(V2, ... E ...))  
    if(lbl == "lambda" && node->children.size() > 2) {
        auto e    = node->children.back();
        auto body = e;
        for(int i=(int)node->children.size()-2; i>=0; --i) {
            body = makeNode("lambda", node->children[i], body);
        }
        return body;
    }

    // and: and(=(x1,E1), =(x2,E2), ...) ->  =( ,(x1,x2,...), tau(E1,E2,...) ) 
    if(lbl == "and") {
        auto commaNode = std::make_shared<ASTNode>(",");
        auto tauNode   = std::make_shared<ASTNode>("tau");
        for(auto& eq : node->children) {
            commaNode->addChild(eq->children[0]);
            tauNode->addChild(eq->children[1]);
        }
        return makeNode("=", commaNode, tauNode);
    }

    // rec: rec(=(x, E)) ->  =( x, gamma(YSTAR, lambda(x, E)) ) 
    if(lbl == "rec") {
        auto eq  = node->children[0];
        auto x   = eq->children[0];
        auto e   = eq->children[1];
        auto lam = makeNode("lambda", x, e);
        auto ys  = std::make_shared<ASTNode>("YSTAR");
        auto gam = makeNode("gamma", ys, lam);
        return makeNode("=", x, gam);
    }

    // within: within(D1, D2)
    //   D1 = =(x1, E1), D2 = =(x2, E2) ->  =( x2, gamma(lambda(x1, E2), E1) ) 
    if(lbl == "within") {
        auto d1 = node->children[0];  // =(x1, E1)
        auto d2 = node->children[1];  // =(x2, E2)
        auto x1 = d1->children[0];
        auto e1 = d1->children[1];
        auto x2 = d2->children[0];
        auto e2 = d2->children[1];
        auto lam = makeNode("lambda", x1, e2);
        auto gam = makeNode("gamma", lam, e1);
        return makeNode("=", x2, gam);
    }

    // @ (infix application): left @fname right  ->  gamma(gamma(fname, left), right)
    if(lbl == "@") {
        auto left  = node->children[0];
        auto fname = node->children[1]; // <IDENTIFIER> node
        auto right = node->children[2];
        auto inner = makeNode("gamma", fname, left);
        return makeNode("gamma", inner, right);
    }

    // No rule matches -> return as-is
    return node;
}
