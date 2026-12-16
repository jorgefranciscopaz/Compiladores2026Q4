#include "Workspace.hpp"
#include <charconv>
#include <limits>

namespace minilang {
namespace {
ExprPtr node(Op op, SourceLocation loc, ExprPtr a = {}, ExprPtr b = {}) {
    auto e = std::make_unique<Expr>(); e->op = op; e->loc = loc;
    e->left = std::move(a); e->right = std::move(b); return e;
}
StmtPtr stmt(Kind kind, SourceLocation loc) {
    auto s = std::make_unique<Stmt>(); s->kind = kind; s->loc = loc; return s;
}
Target target(Token t) { return {t.text, t.loc}; }
}
ExprPtr choice(SourceLocation loc, ExprPtr condition, ExprPtr yes, ExprPtr no) {
    auto e = node(Op::Choice, loc, std::move(condition), std::move(yes));
    e->other = std::move(no); return e;
}
std::string dump(const Expr& e) {
    static constexpr const char* ops[] = {"", "", "", "neg", "+", "*", "/", "<", "&&", "||", "?:"};
    if (e.op == Op::Integer) return std::to_string(std::get<int32_t>(e.value));
    if (e.op == Op::Boolean) return std::get<bool>(e.value) ? "true" : "false";
    if (e.op == Op::Name) return e.name;
    auto text = std::string("(") + ops[static_cast<int>(e.op)] + " " + dump(*e.left);
    if (e.right) text += " " + dump(*e.right);
    if (e.other) text += " " + dump(*e.other);
    return text + ")";
}
Token Parser::take() { auto t = current_; current_ = lexer_.nextToken(); return t; }
Token Parser::require(Tok k) {
    if (current_.kind != k) throw Diagnostic("P01", current_.loc, "token inesperado");
    return take();
}
bool Parser::accept(Tok k) { if (current_.kind != k) return false; take(); return true; }
ExprPtr Parser::parse() { auto e = parseConditional(); require(Tok::Eof); return e; }
StmtPtr Parser::parseStatement() { auto s = statement(); require(Tok::Eof); return s; }
ExprPtr Parser::parseOr() {
    const auto start = current_.loc;
    auto left = parseAnd();
    while (current_.kind == Tok::OrOr) {
        const auto op = Op::Or; take();
        auto right = parseAnd();
        left = node(op, start, std::move(left), std::move(right));
    }
    return left;
}
ExprPtr Parser::parseAnd() {
    const auto start = current_.loc;
    auto left = comparison();
    while (current_.kind == Tok::AndAnd) {
        const auto op = Op::And; take();
        auto right = comparison();
        left = node(op, start, std::move(left), std::move(right));
    }
    return left;
}
ExprPtr Parser::comparison() {
    const auto start = current_.loc;
    auto left = sum();
    while (current_.kind == Tok::Lt) {
        const auto op = Op::Less; take();
        auto right = sum();
        left = node(op, start, std::move(left), std::move(right));
    }
    return left;
}
ExprPtr Parser::sum() {
    const auto start = current_.loc;
    auto left = product();
    while (current_.kind == Tok::Plus) {
        const auto op = Op::Add; take();
        auto right = product();
        left = node(op, start, std::move(left), std::move(right));
    }
    return left;
}
ExprPtr Parser::product() {
    const auto start = current_.loc;
    auto left = unary();
    while (current_.kind == Tok::Star || current_.kind == Tok::Slash) {
        const auto op = current_.kind == Tok::Star ? Op::Mul : Op::Div; take();
        auto right = unary();
        left = node(op, start, std::move(left), std::move(right));
    }
    return left;
}
ExprPtr Parser::unary() {
    if (current_.kind != Tok::Minus) return primary();
    auto loc = take().loc; return node(Op::Neg, loc, unary());
}
ExprPtr Parser::primary() {
    auto t = current_;
    if (accept(Tok::LParen)) { auto e = parseConditional(); require(Tok::RParen); return e; }
    if (accept(Tok::Number)) {
        int32_t v{};
        if (std::from_chars(t.text.data(), t.text.data()+t.text.size(), v).ec != std::errc{})
            throw Diagnostic("P01", t.loc, "literal fuera de rango");
        auto e = node(Op::Integer, t.loc); e->value = v; return e;
    }
    if (accept(Tok::KwTrue) || accept(Tok::KwFalse)) {
        auto e = node(Op::Boolean, t.loc); e->value = t.kind == Tok::KwTrue; return e;
    }
    require(Tok::Ident); auto e = node(Op::Name, t.loc); e->name = t.text; return e;
}
StmtPtr Parser::assignment(bool pairAllowed) {
    auto id = require(Tok::Ident);
    bool pair = pairAllowed && accept(Tok::Comma);
    auto s = stmt(pair ? Kind::Pair : Kind::Assign, id.loc); s->targets[0] = target(id);
    if (pair) s->targets[1] = target(require(Tok::Ident));
    require(Tok::Assign); s->rhs[0] = parseConditional();
    if (pair) { require(Tok::Comma); s->rhs[1] = parseConditional(); }
    return s;
}
StmtPtr Parser::declaration() {
    auto t = take(); auto s = stmt(Kind::Declare, t.loc);
    s->declared = t.kind == Tok::KwBool ? Type::Bool : Type::Int;
    s->targets[0] = target(require(Tok::Ident));
    if (accept(Tok::Assign)) s->rhs[0] = parseConditional();
    return s;
}
StmtPtr Parser::block() {
    auto s = stmt(Kind::Block, require(Tok::LBrace).loc);
    while (!accept(Tok::RBrace)) s->statements.push_back(statement());
    return s;
}
StmtPtr Parser::statement() {
    const auto t = current_; StmtPtr s;
    switch (t.kind) {
    case Tok::LBrace: return block();
    case Tok::Ident: s = assignment(true); break;
    case Tok::KwInt: case Tok::KwBool: s = declaration(); break;
    case Tok::KwContinue: take(); s = stmt(Kind::Continue, t.loc); break;
    case Tok::KwReturn: case Tok::KwPrint:
        take(); s = stmt(t.kind == Tok::KwReturn ? Kind::Return : Kind::Print, t.loc);
        if (s->kind == Kind::Print || current_.kind != Tok::Semi) s->expr = parseConditional();
        break;
    case Tok::KwWhile: case Tok::KwIf:
        take(); s = stmt(t.kind == Tok::KwIf ? Kind::If : Kind::While, t.loc);
        require(Tok::LParen); s->expr = parseConditional(); require(Tok::RParen); s->body = block();
        if (s->kind == Kind::If && accept(Tok::KwElse)) s->otherwise = block();
        return s;
    case Tok::KwFor:
        take(); s = stmt(Kind::For, t.loc); require(Tok::LParen);
        if (current_.kind == Tok::KwInt || current_.kind == Tok::KwBool) {
            s->init = declaration();
            if (!s->init->rhs[0]) throw Diagnostic("P01", current_.loc, "se esperaba inicializador");
        } else if (current_.kind != Tok::Semi) s->init = assignment(false);
        require(Tok::Semi); if (current_.kind != Tok::Semi) s->expr = parseConditional();
        require(Tok::Semi); if (current_.kind != Tok::RParen) s->update = assignment(false);
        require(Tok::RParen); s->body = block(); return s;
    default: throw Diagnostic("P01", t.loc, "se esperaba sentencia");
    }
    require(Tok::Semi); return s;
}
} // namespace minilang
