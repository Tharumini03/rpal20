#include "CSE.h"
#include <iostream>
#include <stdexcept>
#include <sstream>

//  Built-ins 
const std::set<std::string> CSEMachine::BUILTINS = {
    "Print","print","Println","println",
    "Order","Null","null",
    "Isinteger","Isstring","Istuple","Istruthvalue","Isfunction",
    "Stem","Stern","Conc","ItoS","Arity"
};

//  Environment lookup 
Value Environment::lookup(const std::string& name) const {
    auto it = bindings.find(name);
    if(it != bindings.end()) return it->second;
    if(parent) return parent->lookup(name);
    throw std::runtime_error("Undefined variable: " + name);
}

//  valToString 
std::string CSEMachine::valToString(const Value& v) const {
    if(auto* p = std::get_if<int>(&v))         return std::to_string(*p);
    if(auto* p = std::get_if<bool>(&v))        return *p ? "true" : "false";
    if(auto* p = std::get_if<std::string>(&v)) return *p;
    if(std::get_if<std::monostate>(&v))        return "nil";
    if(auto* p = std::get_if<std::shared_ptr<TupleVal>>(&v)) {
        auto& t = *p;
        if(!t || t->elems.empty()) return "nil";
        std::string s = "(";
        for(size_t i = 0; i < t->elems.size(); ++i) {
            if(i) s += ", ";
            s += valToString(t->elems[i]);
        }
        return s + ")";
    }
    if(std::get_if<std::shared_ptr<Closure>>(&v)) return "[closure]";
    return "?";
}

//  applyBuiltin 
Value CSEMachine::applyBuiltin(const std::string& name, const Value& arg) {
    if(name == "Print" || name == "print" || name == "Println" || name == "println") {
        std::cout << valToString(arg) << "\n";
        return std::monostate{};
    }
    if(name == "Order") {
        if(auto* p = std::get_if<std::shared_ptr<TupleVal>>(&arg))
            return (int)(*p)->elems.size();
        if(std::get_if<std::monostate>(&arg)) return 0;
        throw std::runtime_error("Order: not a tuple, got: " + valToString(arg));
    }
    if(name == "Null" || name == "null") {
        if(auto* p = std::get_if<std::shared_ptr<TupleVal>>(&arg))
            return (bool)(*p)->elems.empty();
        if(std::get_if<std::monostate>(&arg)) return true;
        return false;
    }
    if(name == "Isinteger")    return (bool)std::holds_alternative<int>(arg);
    if(name == "Isstring") {
        if(!std::holds_alternative<std::string>(arg)) return false;
        return (bool)!BUILTINS.count(std::get<std::string>(arg));
    }
    if(name == "Istuple") {
        if(std::get_if<std::monostate>(&arg)) return true;
        return (bool)std::holds_alternative<std::shared_ptr<TupleVal>>(arg);
    }
    if(name == "Istruthvalue") return (bool)std::holds_alternative<bool>(arg);
    if(name == "Isfunction")   return (bool)std::holds_alternative<std::shared_ptr<Closure>>(arg);
    if(name == "Stem") {
        const auto& s = std::get<std::string>(arg);
        return s.empty() ? std::string("") : std::string(1, s[0]);
    }
    if(name == "Stern") {
        const auto& s = std::get<std::string>(arg);
        return s.empty() ? std::string("") : s.substr(1);
    }
    if(name == "ItoS")  return std::to_string(std::get<int>(arg));
    if(name == "Arity") return 1;
    if(name == "Conc") {
        const auto& s1 = std::get<std::string>(arg);
        return std::string("@@Conc:") + s1;
    }
    throw std::runtime_error("Unknown builtin: " + name);
}

// makeSeqNode: helper to create a @@seq marker node carrying a child subtree.
static std::shared_ptr<ASTNode> makeSeqNode(const std::string& tag,
                                             const std::shared_ptr<ASTNode>& child) {
    auto nd = std::make_shared<ASTNode>(tag);
    if(child) nd->addChild(child);
    return nd;
}

// pushControl: translate one ASTNode into ctrl stack entries.
void CSEMachine::pushControl(const std::shared_ptr<ASTNode>& nd) {
    if(!nd) return;
    const std::string& L = nd->label;

    //  Leaves: pushed directly 
    if(L == "<IDENTIFIER>" || L == "<INTEGER>" || L == "<STRING>" ||
       L == "true" || L == "false" || L == "nil" || L == "dummy" ||
       L == "YSTAR") {
        ctrl.push_back(nd);
        return;
    }

    //  lambda → wrap as @@lambda so main loop creates a closure 
    if(L == "lambda") {
        auto mk = std::make_shared<ASTNode>("@@lambda");
        mk->addChild(nd);
        ctrl.push_back(mk);
        return;
    }

    //  gamma: two-phase sequential evaluation 
    if(L == "gamma") {
        ctrl.push_back(makeSeqNode("@@seq_arg", nd->children[1])); // deeper
        pushControl(nd->children[0]);                               // fn on top
        return;
    }

    //  Binary operators: two-phase sequential evaluation 
    {
        static const std::set<std::string> BINOPS = {
            "+","-","*","/","**","aug","or","&","gr","ge","ls","le","eq","ne"
        };
        if(BINOPS.count(L)) {
            ctrl.push_back(makeSeqNode("@@seq_right_" + L, nd->children[1])); // deeper
            pushControl(nd->children[0]);                                       // left on top
            return;
        }
    }

    //  Unary operators 
    if(L == "neg" || L == "not") {
        ctrl.push_back(std::make_shared<ASTNode>("@@un_" + L));
        pushControl(nd->children[0]);
        return;
    }

    //  Conditional: lazy (only chosen branch is evaluated) 
    if(L == "->") {
        auto marker = std::make_shared<ASTNode>("@@cond_branch");
        marker->addChild(nd->children[1]); // then-subtree
        marker->addChild(nd->children[2]); // else-subtree
        ctrl.push_back(marker);
        pushControl(nd->children[0]);      // condition on top
        return;
    }

    //  tau: collect N children into a tuple 
    if(L == "tau") {
        size_t n = nd->children.size();
        ctrl.push_back(std::make_shared<ASTNode>("@@tau_" + std::to_string(n)));
        for(int i = (int)n - 1; i >= 0; --i)
            pushControl(nd->children[i]);
        return;
    }

    //  = (definition/binding) 
    if(L == "=") {
        auto& pat = nd->children[0];
        std::string marker;
        if(pat->label == ",") {
            std::string names;
            for(auto& ch : pat->children) {
                if(!names.empty()) names += ",";
                names += ch->value;
            }
            marker = "@@bind_tuple_" + names;
        } else {
            marker = "@@bind_" + pat->value;
        }
        ctrl.push_back(std::make_shared<ASTNode>(marker));
        pushControl(nd->children[1]);  // RHS on top → eval'd first
        return;
    }

    // push children right-to-left 
    for(int i = (int)nd->children.size() - 1; i >= 0; --i)
        pushControl(nd->children[i]);
}

// the main CSE loop
void CSEMachine::evaluate(const std::shared_ptr<ASTNode>& st) {
    env = std::make_shared<Environment>();
    ctrl.clear(); stk.clear(); envStack.clear();
    pushControl(st);

    while(!ctrl.empty()) {
        auto nd = ctrl.back();
        ctrl.pop_back();
        const std::string& L = nd->label;

        //  Literals 
        if(L == "<INTEGER>") { stk.push_back(std::stoi(nd->value)); continue; }
        if(L == "<STRING>")  { stk.push_back(nd->value);            continue; }
        if(L == "true")      { stk.push_back(true);                 continue; }
        if(L == "false")     { stk.push_back(false);                continue; }
        if(L == "nil" || L == "dummy") { stk.push_back(std::monostate{}); continue; }
        if(L == "YSTAR")     { stk.push_back(std::string("@@YSTAR")); continue; }

        //  Identifier lookup 
        if(L == "<IDENTIFIER>") {
            if(BUILTINS.count(nd->value))
                stk.push_back(nd->value);
            else
                stk.push_back(env->lookup(nd->value));
            continue;
        }

        //  @@lambda → create closure 
        if(L == "@@lambda") {
            auto lamNd = nd->children[0];
            auto clo   = std::make_shared<Closure>();
            clo->env   = env;
            clo->body  = lamNd->children[1];
            auto& pNd  = lamNd->children[0];
            if(pNd->label == "<IDENTIFIER>") {
                clo->param = pNd->value;
            } else if(pNd->label == ",") {
                clo->param = ",";
                for(auto& ch : pNd->children) clo->params.push_back(ch->value);
            } else if(pNd->label == "()") {
                clo->param = "()";
            } else {
                clo->param = pNd->value;
            }
            stk.push_back(clo);
            continue;
        }

        //  @@seq_arg: Phase 2 of gamma — fn is on stk, now evaluate arg 
        if(L == "@@seq_arg") {
            // fn is already on stk. Push @@gamma (deeper), then arg subtree (top).
            ctrl.push_back(std::make_shared<ASTNode>("@@gamma"));
            pushControl(nd->children[0]); // arg subtree
            continue;
        }

        //  @@gamma: apply fn to arg 
        if(L == "@@gamma") {
            Value arg = stk.back(); stk.pop_back();  // arg on top (eval'd second)
            Value fn  = stk.back(); stk.pop_back();  // fn below (eval'd first)

            //  String: builtin or partial 
            if(auto* ps = std::get_if<std::string>(&fn)) {
                const std::string& sn = *ps;

                // YSTAR: Y combinator for 'rec'
                if(sn == "@@YSTAR") {
                    if(!std::holds_alternative<std::shared_ptr<Closure>>(arg))
                        throw std::runtime_error("YSTAR applied to non-closure");
                    auto f = std::get<std::shared_ptr<Closure>>(arg);
                    auto recEnv  = std::make_shared<Environment>(f->env);
                    auto innerLam = f->body; // should be a lambda ASTNode
                    auto recClo  = std::make_shared<Closure>();
                    recClo->env  = recEnv;
                    if(innerLam->label == "lambda") {
                        auto& pNd = innerLam->children[0];
                        if(pNd->label == "<IDENTIFIER>") {
                            recClo->param = pNd->value;
                        } else if(pNd->label == ",") {
                            recClo->param = ",";
                            for(auto& ch : pNd->children)
                                recClo->params.push_back(ch->value);
                        } else if(pNd->label == "()") {
                            recClo->param = "()";
                        } else {
                            recClo->param = pNd->value;
                        }
                        recClo->body = innerLam->children[1];
                    } else {
                        recClo->param  = f->param;
                        recClo->params = f->params;
                        recClo->body   = f->body;
                    }
                    recEnv->bind(f->param, Value(recClo));
                    stk.push_back(Value(recClo));
                    continue;
                }

                // Conc second argument (curried concatenation)
                if(sn.rfind("@@Conc:", 0) == 0) {
                    std::string s1 = sn.substr(7);
                    const std::string& s2 = std::get<std::string>(arg);
                    stk.push_back(s1 + s2);
                    continue;
                }

                // Regular builtin
                if(BUILTINS.count(sn)) {
                    stk.push_back(applyBuiltin(sn, arg));
                    continue;
                }

                throw std::runtime_error("Cannot apply string '" + sn + "' as function");
            }

            //  Closure application 
            if(auto* pc = std::get_if<std::shared_ptr<Closure>>(&fn)) {
                auto clo    = *pc;
                auto newEnv = std::make_shared<Environment>(clo->env);

                if(clo->param == ",") {
                    // Tuple-pattern destructure
                    if(!std::holds_alternative<std::shared_ptr<TupleVal>>(arg))
                        throw std::runtime_error(
                            "Expected tuple for pattern match, got: " + valToString(arg));
                    auto& tv = std::get<std::shared_ptr<TupleVal>>(arg);
                    if(tv->elems.size() != clo->params.size())
                        throw std::runtime_error(
                            "Tuple arity mismatch: expected "
                            + std::to_string(clo->params.size())
                            + " got " + std::to_string(tv->elems.size()));
                    for(size_t i = 0; i < clo->params.size(); ++i)
                        newEnv->bind(clo->params[i], tv->elems[i]);
                } else if(clo->param == "()") {
                    // zero-arg: ignore arg
                } else {
                    newEnv->bind(clo->param, arg);
                }

                envStack.push_back(env);
                env = newEnv;
                ctrl.push_back(std::make_shared<ASTNode>("@@restore_env"));
                pushControl(clo->body);
                continue;
            }

            //  Tuple indexing: tuple applied to integer (1-based) 
            if(auto* pt = std::get_if<std::shared_ptr<TupleVal>>(&fn)) {
                if(auto* pi = std::get_if<int>(&arg)) {
                    int idx = *pi;
                    auto& elems = (*pt)->elems;
                    if(idx < 1 || idx > (int)elems.size())
                        throw std::runtime_error(
                            "Tuple index out of range: " + std::to_string(idx));
                    stk.push_back(elems[idx - 1]);
                    continue;
                }
            }

            throw std::runtime_error(
                "Cannot apply: " + valToString(fn) + " to: " + valToString(arg));
        }

        //  @@restore_env 
        if(L == "@@restore_env") {
            if(!envStack.empty()) {
                env = envStack.back();
                envStack.pop_back();
            }
            continue;
        }

        //  @@cond_branch: conditional (lazy)
        if(L == "@@cond_branch") {
            Value condV = stk.back(); stk.pop_back();
            if(!std::holds_alternative<bool>(condV))
                throw std::runtime_error(
                    "Condition must be boolean, got: " + valToString(condV));
            if(std::get<bool>(condV))
                pushControl(nd->children[0]); // then
            else
                pushControl(nd->children[1]); // else
            continue;
        }

        //  @@tau_N: collect N values into a tuple 
        if(L.rfind("@@tau_", 0) == 0) {
            int n = std::stoi(L.substr(6));
            auto tup = std::make_shared<TupleVal>();
            tup->elems.resize(n);
            for(int i = n - 1; i >= 0; --i) {
                tup->elems[i] = stk.back(); stk.pop_back();
            }
            stk.push_back(tup);
            continue;
        }

        //  @@bind_<name> / @@bind_tuple_<names> 
        if(L.rfind("@@bind_", 0) == 0) {
            std::string rest = L.substr(7);
            if(rest.rfind("tuple_", 0) == 0) {
                std::string nameList = rest.substr(6);
                std::vector<std::string> names;
                std::stringstream ss(nameList); std::string nm;
                while(std::getline(ss, nm, ',')) names.push_back(nm);
                Value v = stk.back(); stk.pop_back();
                auto& tv = std::get<std::shared_ptr<TupleVal>>(v);
                for(size_t i = 0; i < names.size(); ++i)
                    env->bind(names[i], tv->elems[i]);
            } else {
                Value v = stk.back(); stk.pop_back();
                env->bind(rest, v);
            }
            continue;
        }

        //  @@seq_right_<op>: Phase 2 of binary op — left is on stk 
        if(L.rfind("@@seq_right_", 0) == 0) {
            std::string op = L.substr(12);
            ctrl.push_back(std::make_shared<ASTNode>("@@bin_" + op)); // deeper
            pushControl(nd->children[0]); // right subtree on top → evaluate next
            continue;
        }

        //  @@bin_<op>: apply binary operator 
        if(L.rfind("@@bin_", 0) == 0) {
            std::string op = L.substr(6);
            Value rv = stk.back(); stk.pop_back();  // right 
            Value lv = stk.back(); stk.pop_back();  // left  

            if(op == "+") { stk.push_back(std::get<int>(lv) + std::get<int>(rv)); continue; }
            if(op == "-") { stk.push_back(std::get<int>(lv) - std::get<int>(rv)); continue; }
            if(op == "*") { stk.push_back(std::get<int>(lv) * std::get<int>(rv)); continue; }
            if(op == "/") {
                if(std::get<int>(rv) == 0) throw std::runtime_error("Division by zero");
                stk.push_back(std::get<int>(lv) / std::get<int>(rv)); continue;
            }
            if(op == "**") {
                int base = std::get<int>(lv), exp = std::get<int>(rv), res = 1;
                if(exp < 0) throw std::runtime_error("Negative exponent");
                for(int i = 0; i < exp; ++i) res *= base;
                stk.push_back(res); continue;
            }
            if(op == "aug") {
                auto tup = std::make_shared<TupleVal>();
                if(auto* p = std::get_if<std::shared_ptr<TupleVal>>(&lv))
                    tup->elems = (*p)->elems;
                else if(!std::get_if<std::monostate>(&lv))
                    tup->elems.push_back(lv);
                tup->elems.push_back(rv);
                stk.push_back(tup); continue;
            }
            if(op == "or") { stk.push_back(std::get<bool>(lv) || std::get<bool>(rv)); continue; }
            if(op == "&")  { stk.push_back(std::get<bool>(lv) && std::get<bool>(rv)); continue; }

            if(op == "eq" || op == "ne") {
                bool eq = false;
                if(std::holds_alternative<int>(lv) && std::holds_alternative<int>(rv))
                    eq = (std::get<int>(lv) == std::get<int>(rv));
                else if(std::holds_alternative<bool>(lv) && std::holds_alternative<bool>(rv))
                    eq = (std::get<bool>(lv) == std::get<bool>(rv));
                else if(std::holds_alternative<std::string>(lv) && std::holds_alternative<std::string>(rv))
                    eq = (std::get<std::string>(lv) == std::get<std::string>(rv));
                else if(std::holds_alternative<std::monostate>(lv) && std::holds_alternative<std::monostate>(rv))
                    eq = true;
                stk.push_back(op == "eq" ? eq : !eq);
                continue;
            }
            if(op == "gr" || op == "ge" || op == "ls" || op == "le") {
                bool res = false;
                if(std::holds_alternative<int>(lv) && std::holds_alternative<int>(rv)) {
                    int a = std::get<int>(lv), b = std::get<int>(rv);
                    if(op=="gr") res=a>b; else if(op=="ge") res=a>=b;
                    else if(op=="ls") res=a<b; else res=a<=b;
                } else if(std::holds_alternative<std::string>(lv) &&
                           std::holds_alternative<std::string>(rv)) {
                    auto& a=std::get<std::string>(lv); auto& b=std::get<std::string>(rv);
                    if(op=="gr") res=a>b; else if(op=="ge") res=a>=b;
                    else if(op=="ls") res=a<b; else res=a<=b;
                } else {
                    throw std::runtime_error("Cannot compare with " + op);
                }
                stk.push_back(res); continue;
            }
            throw std::runtime_error("Unknown binary op: " + op);
        }

        //  @@un_<op>: unary operator 
        if(L.rfind("@@un_", 0) == 0) {
            std::string op = L.substr(5);
            Value v = stk.back(); stk.pop_back();
            if(op == "neg") { stk.push_back(-std::get<int>(v));  continue; }
            if(op == "not") { stk.push_back(!std::get<bool>(v)); continue; }
            throw std::runtime_error("Unknown unary op: " + op);
        }

        throw std::runtime_error("CSE: unhandled control node: '" + L + "'");
    }
}