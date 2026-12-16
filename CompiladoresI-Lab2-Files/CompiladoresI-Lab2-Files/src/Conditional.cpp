#include "Workspace.hpp"
namespace minilang {
// conditional → or [ "?" conditional ":" conditional ]
ExprPtr Parser::parseConditional() {
    // Se guarda antes de parseOr: si la condición empieza con '(', el nodo se ubica en el paréntesis.
    const auto start = current_.loc;
    auto condition = parseOr();
    if (!accept(Tok::Question)) return condition;
    auto yes = parseConditional();
    require(Tok::Colon);
    auto no = parseConditional(); // La recursión por la derecha da la asociatividad derecha.
    return choice(start, std::move(condition), std::move(yes), std::move(no));
}
}
