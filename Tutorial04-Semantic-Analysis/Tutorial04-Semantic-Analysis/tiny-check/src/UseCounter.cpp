#include "UseCounter.hpp"
#include "Todo.hpp"
#include "TreeWalker.hpp"

namespace tiny {

// TODO Step 1: write the class UseCounter here.
//   - It derives from TreeWalker, so it already visits every node.
//   - It overrides only the visit() for Ident.
//   - It keeps the counts in a std::map<std::string, int>.

std::map<std::string, int> countUses([[maybe_unused]] const Program& program) {
    // TODO Step 1: run a UseCounter over the program and return its counts.
    todo("Step 1: countUses() in UseCounter.cpp");
}

} // namespace tiny
