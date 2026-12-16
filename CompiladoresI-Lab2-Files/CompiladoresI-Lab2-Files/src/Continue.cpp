#include "Workspace.hpp"
namespace minilang {
Result Interpreter::blockContents(const Stmt& block, Env& env) {
    for (const auto& child : block.statements) {
        auto r = exec(*child, env);
        // Return y Continue interrumpen el bloque y se propagan a quien lo contiene.
        if (r.flow != Flow::Normal) return r;
    }
    return {};
}
Result Interpreter::loop(const Stmt& s, Env& header) {
    if (s.init) exec(*s.init, header);
    while (!s.expr || std::get<bool>(eval(*s.expr, header))) {
        auto r = exec(*s.body, header);
        if (r.flow == Flow::Return) return r; // Sale del ciclo sin ejecutar update.
        // Normal y Continue terminan solo esta iteración: el ciclo consume el Continue.
        if (s.update) exec(*s.update, header);
    }
    return {};
}
}
