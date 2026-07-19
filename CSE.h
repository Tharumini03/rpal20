#pragma once
#include "AST.h"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <variant>
#include <set>

// ── Forward declarations ──────────────────────────────────────────────────────
struct Environment;
struct Closure;
struct TupleVal;

// ── Value ─────────────────────────────────────────────────────────────────────
using Value = std::variant<
    int,
    bool,
    std::string,               // string literal, builtin name, or partial-app token
    std::shared_ptr<Closure>,
    std::shared_ptr<TupleVal>,
    std::monostate             // nil / dummy / void result
>;

// ── Closure ───────────────────────────────────────────────────────────────────
struct Closure {
    std::string                  param;   // identifier, "," (tuple-pattern), or "()"
    std::vector<std::string>     params;  // filled when param == ","
    std::shared_ptr<ASTNode>     body;
    std::shared_ptr<Environment> env;
};

// ── Tuple ─────────────────────────────────────────────────────────────────────
struct TupleVal { std::vector<Value> elems; };

// ── Environment (linked chain) ────────────────────────────────────────────────
struct Environment {
    std::map<std::string,Value>  bindings;
    std::shared_ptr<Environment> parent;
    explicit Environment(std::shared_ptr<Environment> p=nullptr):parent(p){}
    void  bind(const std::string& n,Value v){ bindings[n]=std::move(v); }
    Value lookup(const std::string& n) const;
};

// ── CSE Machine ───────────────────────────────────────────────────────────────
class CSEMachine {
public:
    void evaluate(const std::shared_ptr<ASTNode>& st);

private:
    std::vector<std::shared_ptr<ASTNode>>     ctrl;            // control stack
    std::vector<Value>                         stk;             // value stack
    std::shared_ptr<Environment>               env;             // current env
    std::vector<std::shared_ptr<Environment>>  envStack;        // saved envs

    static const std::set<std::string> BUILTINS;

    void        pushControl(const std::shared_ptr<ASTNode>& node);
    std::string valToString(const Value& v) const;
    Value       applyBuiltin(const std::string& name, const Value& arg);
};