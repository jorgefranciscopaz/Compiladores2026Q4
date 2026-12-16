#include "Workspace.hpp"
namespace minilang {
void Analyzer::checkPair(const Stmt& s, Scope& scope) const {
    // Primero se resuelven ambos destinos (S01) y luego se compara cada valor con el suyo.
    const std::array<Type, 2> wanted{scope.resolve(s.targets[0]), scope.resolve(s.targets[1])};
    for (std::size_t i = 0; i < wanted.size(); ++i)
        if (typeOf(*s.rhs[i], scope) != wanted[i])
            throw Diagnostic("S04", s.targets[i].loc, "tipo incompatible");
}
void Interpreter::execPair(const Stmt& s, Env& env) {
    // Ambos valores se calculan, de izquierda a derecha, antes de modificar cualquier destino.
    auto first = eval(*s.rhs[0], env);
    auto second = eval(*s.rhs[1], env);
    env.resolve(s.targets[0]) = first;
    env.resolve(s.targets[1]) = second;
}
}
