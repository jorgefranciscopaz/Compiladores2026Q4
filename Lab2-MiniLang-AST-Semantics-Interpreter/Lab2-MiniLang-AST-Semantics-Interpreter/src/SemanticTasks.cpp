#include "Semantic.hpp"
#include "Diagnostic.hpp"

namespace minilang {
void Semantic::declare(const std::string&, Symbol, SourceLocation loc, const char*) {
    // TODO B1: insert only in the current scope; use the supplied duplicate rule.
    unfinished(loc, "B1");
}

const Symbol* Semantic::lookup(const std::string&) const {
    // TODO B1: return the nearest visible symbol, or nullptr (not a diagnostic).
    unfinished({1, 1}, "B1");
}

void Semantic::condition(const Expr& e) {
    // TODO B2: use the inferred type of e to enforce S10.
    unfinished(e.loc(), "B2");
}

TypeKind Semantic::call(const CallExpr& c, bool) {
    // TODO B3: validate the call and synthesize its result type.
    unfinished(c.loc(), "B3");
}

void Semantic::checkReturn(const Return& r) {
    // TODO B4: distinguish outside a function, missing value and wrong type.
    unfinished(r.loc(), "B4");
}
} // namespace minilang
