#pragma once
#include <string>

namespace tiny {

// Line and column of the first character of a token (both start at 1).
// Every token and every AST node stores one; error messages print it.
struct SourceLocation {
    int line = 1;
    int column = 1;
};

// "3:7" for line 3, column 7.
inline std::string toString(SourceLocation loc) {
    return std::to_string(loc.line) + ":" + std::to_string(loc.column);
}

} // namespace tiny
