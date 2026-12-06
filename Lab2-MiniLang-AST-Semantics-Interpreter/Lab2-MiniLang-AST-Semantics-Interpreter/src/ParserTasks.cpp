#include "Parser.hpp"
#include "Diagnostic.hpp"

namespace minilang {

StmtPtr Parser::ifStmt() {
    // TODO A2: parse the complete if production, preserving the optional else child.
    unfinished(tok_.loc, "A2");
}

ExprPtr Parser::additive() {
    // TODO A1: extend this production for both operators; keep the term-only case.
    auto lhs = term();
    if (tok_.kind == Tok::Plus || tok_.kind == Tok::Minus)
        unfinished(tok_.loc, "A1");
    return lhs;
}

} // namespace minilang
