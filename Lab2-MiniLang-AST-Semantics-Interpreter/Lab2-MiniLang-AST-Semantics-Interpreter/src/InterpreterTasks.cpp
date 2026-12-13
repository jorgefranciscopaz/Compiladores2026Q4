#include "Interpreter.hpp"
#include "Diagnostic.hpp"
#include <stdexcept>

namespace minilang {
void Environment::assign(const std::string& name, Value value, SourceLocation loc) {
    for(Environment* scope = this; scope; scope = scope->parent){
        auto it = scope->locals.find(name);
        if(it != scope->locals.end()){
            it->second = value;
            return;
        }
    }
    throw std::logic_error("assign to undeclared variable " + name);
}

Value Interpreter::logical(const BinaryExpr& b, Environment& env) {
    // TODO C2: evaluate logical operands left-to-right, with short-circuit.
    unfinished(b.loc(), "C2");
}

ExecResult Interpreter::blockContents(const Block& b, Environment& env) {
    // TODO C3: run the statements in the given environment and propagate Return.
    unfinished(b.loc(), "C3");
}
} // namespace minilang
