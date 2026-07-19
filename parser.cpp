#include "parser.h"
#include <stdexcept>
#include <set>

// ── All RPAL reserved words ───────────────────────────────────────────────────
static const std::set<std::string> KEYWORDS = {
    "let","in","fn","where","aug","or","not","gr","ge","ls","le","eq","ne",
    "true","false","nil","dummy","rec","and","within"
};

// ── token navigation ──────────────────────────────────────────────────────────
Parser::Parser(std::vector<Token> toks) : tokens(std::move(toks)) {}

const Token& Parser::cur() const {
    return tokens[pos];
}
const Token& Parser::peek(int offset) const {
    size_t idx = pos+(size_t)offset;
    if(idx >= tokens.size()) return tokens.back(); // EOF
    return tokens[idx];
}
Token Parser::consume() {
    Token t = tokens[pos];
    if(pos < tokens.size()-1) ++pos;
    return t;
}
Token Parser::expect(TokenType t, const std::string& val) {
    if(cur().type != t || (!val.empty() && cur().value != val)) {
        throw std::runtime_error(
            "Parse error: expected '"+val+"' but got '"+cur().value+"'");
    }
    return consume();
}
bool Parser::check(TokenType t, const std::string& val) const {
    if(cur().type != t) return false;
    if(!val.empty() && cur().value != val) return false;
    return true;
}
bool Parser::isKeyword(const std::string& v) const {
    return KEYWORDS.count(v) > 0;
}

// Rn 
bool Parser::canStartRn() const {
    if(cur().type == TokenType::INTEGER) return true;
    if(cur().type == TokenType::STRING)  return true;
    if(cur().type == TokenType::LPAREN)  return true;
    if(cur().type == TokenType::IDENTIFIER) {
        const std::string& v = cur().value;
        // Only these keywords are valid Rn starters
        if(v=="true"||v=="false"||v=="nil"||v=="dummy") return true;
        // Any non-keyword identifier is valid
        if(!isKeyword(v)) return true;
    }
    return false;
}

// Vb 
bool Parser::canStartVb() const {
    if(cur().type == TokenType::LPAREN) return true;
    if(cur().type == TokenType::IDENTIFIER && !isKeyword(cur().value)) return true;
    return false;
}

// Grammar productions
std::shared_ptr<ASTNode> Parser::parse() { return parseE(); }

// E 
std::shared_ptr<ASTNode> Parser::parseE() {
    if(check(TokenType::IDENTIFIER,"let")) {
        consume();
        auto d  = parseD();
        expect(TokenType::IDENTIFIER,"in");
        auto e  = parseE();
        auto n  = std::make_shared<ASTNode>("let");
        n->addChild(d); n->addChild(e);
        return n;
    }
    if(check(TokenType::IDENTIFIER,"fn")) {
        consume();
        auto n = std::make_shared<ASTNode>("lambda");
        // one or more Vb until we hit '.'
        if(!canStartVb())
            throw std::runtime_error("Expected parameter after 'fn'");
        n->addChild(parseVb());
        while(canStartVb()) n->addChild(parseVb());
        expect(TokenType::OPERATOR,".");
        n->addChild(parseE());
        return n;
    }
    return parseEw();
}

// Ew 
std::shared_ptr<ASTNode> Parser::parseEw() {
    auto t = parseT();
    if(check(TokenType::IDENTIFIER,"where")) {
        consume();
        auto dr = parseDr();
        auto n  = std::make_shared<ASTNode>("where");
        n->addChild(t); n->addChild(dr);
        return n;
    }
    return t;
}

// T 
std::shared_ptr<ASTNode> Parser::parseT() {
    auto ta = parseTa();
    if(!check(TokenType::COMMA)) return ta;
    auto n = std::make_shared<ASTNode>("tau");
    n->addChild(ta);
    while(check(TokenType::COMMA)) {
        consume();
        n->addChild(parseTa());
    }
    return n;
}

// Ta 
std::shared_ptr<ASTNode> Parser::parseTa() {
    auto tc = parseTc();
    while(check(TokenType::IDENTIFIER,"aug")) {
        consume();
        auto r = parseTc();
        auto n = std::make_shared<ASTNode>("aug");
        n->addChild(tc); n->addChild(r);
        tc = n;
    }
    return tc;
}

// Tc 
std::shared_ptr<ASTNode> Parser::parseTc() {
    auto b = parseB();
    if(check(TokenType::OPERATOR,"->")) {
        consume();
        auto thenE = parseTc();
        expect(TokenType::OPERATOR,"|");
        auto elseE = parseTc();
        auto n = std::make_shared<ASTNode>("->");
        n->addChild(b); n->addChild(thenE); n->addChild(elseE);
        return n;
    }
    return b;
}

// B 
std::shared_ptr<ASTNode> Parser::parseB() {
    auto bt = parseBt();
    while(check(TokenType::IDENTIFIER,"or")) {
        consume();
        auto r = parseBt();
        auto n = std::make_shared<ASTNode>("or");
        n->addChild(bt); n->addChild(r);
        bt = n;
    }
    return bt;
}

// Bt
std::shared_ptr<ASTNode> Parser::parseBt() {
    auto bs = parseBs();
    while(check(TokenType::OPERATOR,"&")) {
        consume();
        auto r = parseBs();
        auto n = std::make_shared<ASTNode>("&");
        n->addChild(bs); n->addChild(r);
        bs = n;
    }
    return bs;
}

// Bs 
std::shared_ptr<ASTNode> Parser::parseBs() {
    if(check(TokenType::IDENTIFIER,"not")) {
        consume();
        auto n = std::make_shared<ASTNode>("not");
        n->addChild(parseBp());
        return n;
    }
    return parseBp();
}

// Bp 
std::shared_ptr<ASTNode> Parser::parseBp() {
    auto a = parseA();

    auto makeCmp = [&](const std::string& lbl) -> std::shared_ptr<ASTNode> {
        consume();
        auto r = parseA();
        auto n = std::make_shared<ASTNode>(lbl);
        n->addChild(a); n->addChild(r);
        return n;
    };

    if(check(TokenType::IDENTIFIER,"gr") || check(TokenType::OPERATOR,">"))   return makeCmp("gr");
    if(check(TokenType::IDENTIFIER,"ge") || check(TokenType::OPERATOR,">="))  return makeCmp("ge");
    if(check(TokenType::IDENTIFIER,"ls") || check(TokenType::OPERATOR,"<"))   return makeCmp("ls");
    if(check(TokenType::IDENTIFIER,"le") || check(TokenType::OPERATOR,"<="))  return makeCmp("le");
    if(check(TokenType::IDENTIFIER,"eq"))                                      return makeCmp("eq");
    if(check(TokenType::IDENTIFIER,"ne"))                                      return makeCmp("ne");
    return a;
}

// A 
std::shared_ptr<ASTNode> Parser::parseA() {
    // Unary
    if(check(TokenType::OPERATOR,"-")) {
        consume();
        auto n = std::make_shared<ASTNode>("neg");
        n->addChild(parseAt());
        return n;
    }
    if(check(TokenType::OPERATOR,"+")) {
        consume();
        return parseAt();  // unary + is identity
    }
    auto at = parseAt();
    while(check(TokenType::OPERATOR,"+")||check(TokenType::OPERATOR,"-")) {
        std::string op = consume().value;
        auto r = parseAt();
        auto n = std::make_shared<ASTNode>(op);
        n->addChild(at); n->addChild(r);
        at = n;
    }
    return at;
}

// At 
std::shared_ptr<ASTNode> Parser::parseAt() {
    auto af = parseAf();
    while(check(TokenType::OPERATOR,"*")||check(TokenType::OPERATOR,"/")) {
        std::string op = consume().value;
        auto r = parseAf();
        auto n = std::make_shared<ASTNode>(op);
        n->addChild(af); n->addChild(r);
        af = n;
    }
    return af;
}

// Af 
std::shared_ptr<ASTNode> Parser::parseAf() {
    auto ap = parseAp();
    if(check(TokenType::OPERATOR,"**")) {
        consume();
        auto r = parseAf();
        auto n = std::make_shared<ASTNode>("**");
        n->addChild(ap); n->addChild(r);
        return n;
    }
    return ap;
}

// Ap 
std::shared_ptr<ASTNode> Parser::parseAp() {
    auto r = parseR();
    while(check(TokenType::OPERATOR,"@")) {
        consume();
        std::string name = expect(TokenType::IDENTIFIER).value;
        auto idN = std::make_shared<ASTNode>("<IDENTIFIER>",name);
        auto rn  = parseR();
        auto n   = std::make_shared<ASTNode>("@");
        n->addChild(r); n->addChild(idN); n->addChild(rn);
        r = n;
    }
    return r;
}

// R 
std::shared_ptr<ASTNode> Parser::parseR() {
    auto rn = parseRn();
    while(canStartRn()) {
        auto arg = parseRn();
        auto n   = std::make_shared<ASTNode>("gamma");
        n->addChild(rn); n->addChild(arg);
        rn = n;
    }
    return rn;
}

// Rn 
std::shared_ptr<ASTNode> Parser::parseRn() {
    if(cur().type == TokenType::INTEGER)
        return std::make_shared<ASTNode>("<INTEGER>", consume().value);
    if(cur().type == TokenType::STRING)
        return std::make_shared<ASTNode>("<STRING>",  consume().value);
    if(cur().type == TokenType::LPAREN) {
        consume();
        auto e = parseE();
        expect(TokenType::RPAREN);
        return e;
    }
    if(cur().type == TokenType::IDENTIFIER) {
        std::string v = cur().value;
        if(v=="true")  { consume(); return std::make_shared<ASTNode>("true"); }
        if(v=="false") { consume(); return std::make_shared<ASTNode>("false"); }
        if(v=="nil")   { consume(); return std::make_shared<ASTNode>("nil"); }
        if(v=="dummy") { consume(); return std::make_shared<ASTNode>("dummy"); }
        if(!isKeyword(v)) {
            return std::make_shared<ASTNode>("<IDENTIFIER>", consume().value);
        }
    }
    throw std::runtime_error("Unexpected token in Rn: '"+cur().value+"'");
}

// Definitions

// D 
std::shared_ptr<ASTNode> Parser::parseD() {
    auto da = parseDa();
    if(check(TokenType::IDENTIFIER,"within")) {
        consume();
        auto d = parseD();
        auto n = std::make_shared<ASTNode>("within");
        n->addChild(da); n->addChild(d);
        return n;
    }
    return da;
}

// Da 
std::shared_ptr<ASTNode> Parser::parseDa() {
    auto dr = parseDr();
    if(!check(TokenType::IDENTIFIER,"and")) return dr;
    auto n = std::make_shared<ASTNode>("and");
    n->addChild(dr);
    while(check(TokenType::IDENTIFIER,"and")) {
        consume();
        n->addChild(parseDr());
    }
    return n;
}

// Dr 
std::shared_ptr<ASTNode> Parser::parseDr() {
    if(check(TokenType::IDENTIFIER,"rec")) {
        consume();
        auto n = std::make_shared<ASTNode>("rec");
        n->addChild(parseDb());
        return n;
    }
    return parseDb();
}

// Db 
std::shared_ptr<ASTNode> Parser::parseDb() {
    // '(' D ')'
    if(check(TokenType::LPAREN)) {
        consume();
        auto d = parseD();
        expect(TokenType::RPAREN);
        return d;
    }

    if(cur().type != TokenType::IDENTIFIER || isKeyword(cur().value))
        throw std::runtime_error("Expected identifier in definition, got: '"+cur().value+"'");

    std::string firstName = consume().value;

    if(check(TokenType::COMMA) || check(TokenType::OPERATOR,"=")) {
        std::vector<std::string> names;
        names.push_back(firstName);
        while(check(TokenType::COMMA)) {
            consume();
            names.push_back(expect(TokenType::IDENTIFIER).value);
        }
        expect(TokenType::OPERATOR,"=");
        auto e = parseE();
        auto n = std::make_shared<ASTNode>("=");
        if(names.size()==1) {
            n->addChild(std::make_shared<ASTNode>("<IDENTIFIER>",names[0]));
        } else {
            auto cn = std::make_shared<ASTNode>(",");
            for(auto& nm : names)
                cn->addChild(std::make_shared<ASTNode>("<IDENTIFIER>",nm));
            n->addChild(cn);
        }
        n->addChild(e);
        return n;
    }

    if(canStartVb()) {
        auto n = std::make_shared<ASTNode>("function_form");
        n->addChild(std::make_shared<ASTNode>("<IDENTIFIER>",firstName));
        // one or more Vb until '='
        n->addChild(parseVb());
        while(canStartVb()) n->addChild(parseVb());
        expect(TokenType::OPERATOR,"=");
        n->addChild(parseE());
        return n;
    }

    throw std::runtime_error("Unexpected token after identifier '"+firstName+"' in definition: '"+cur().value+"'");
}

// Vb 
std::shared_ptr<ASTNode> Parser::parseVb() {
    if(cur().type==TokenType::IDENTIFIER && !isKeyword(cur().value))
        return std::make_shared<ASTNode>("<IDENTIFIER>",consume().value);
    if(check(TokenType::LPAREN)) {
        consume();
        if(check(TokenType::RPAREN)) {
            consume();
            return std::make_shared<ASTNode>("()");
        }
        auto vl = parseVl();
        expect(TokenType::RPAREN);
        return vl;
    }
    throw std::runtime_error("Expected Vb but got: '"+cur().value+"'");
}

// Vl 
std::shared_ptr<ASTNode> Parser::parseVl() {
    std::string first = expect(TokenType::IDENTIFIER).value;
    auto firstNode = std::make_shared<ASTNode>("<IDENTIFIER>",first);
    if(!check(TokenType::COMMA)) return firstNode;
    auto n = std::make_shared<ASTNode>(",");
    n->addChild(firstNode);
    while(check(TokenType::COMMA)) {
        consume();
        n->addChild(std::make_shared<ASTNode>("<IDENTIFIER>",
                        expect(TokenType::IDENTIFIER).value));
    }
    return n;
}