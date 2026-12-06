#include "Interpreter.hpp"
#include "Diagnostic.hpp"

namespace minilang {
void Environment::assign(const std::string&, Value, SourceLocation loc) {
    // TODO C1: change the nearest visible binding; never declare a new one here.
    unfinished(loc, "C1");
}

Value Interpreter::logical(const BinaryExpr& b, Environment&) {
    // TODO C2: evaluate logical operands left-to-right, with short-circuit.
    unfinished(b.loc(), "C2");
}

ExecResult Interpreter::blockContents(const Block& b, Environment&) {
    // TODO C3: run the statements in the given environment and propagate Return.
    unfinished(b.loc(), "C3");
}
} // namespace minilang
