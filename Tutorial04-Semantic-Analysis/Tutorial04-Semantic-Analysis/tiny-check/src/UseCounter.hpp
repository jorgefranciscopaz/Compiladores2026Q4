#pragma once
#include <map>
#include <string>
#include "Ast.hpp"

namespace tiny {

// Step 1. Counts how many times each variable is *read*, that is, how many
// Ident nodes use each name. Assignment targets are not reads.
// Names that are never read do not appear in the result.
std::map<std::string, int> countUses(const Program& program);

} // namespace tiny
