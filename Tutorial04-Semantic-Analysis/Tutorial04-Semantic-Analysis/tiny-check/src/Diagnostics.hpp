#pragma once
#include <algorithm>
#include <ostream>
#include <string>
#include <utility>
#include <vector>
#include "SourceLocation.hpp"

namespace tiny {

struct Diagnostic {
    SourceLocation loc;
    std::string message;
};

// Collects every semantic error. The checker never stops at the first one.
class Diagnostics {
public:
    void error(SourceLocation loc, std::string message) {
        list_.push_back({loc, std::move(message)});
    }

    bool empty() const { return list_.empty(); }

    // Prints "file:line:column: error: message", one per line, sorted by
    // position. Errors at the same position keep the order they were reported.
    void print(std::ostream& os, const std::string& file) const {
        std::vector<Diagnostic> sorted = list_;
        std::stable_sort(sorted.begin(), sorted.end(), [](const Diagnostic& a, const Diagnostic& b) {
            if (a.loc.line != b.loc.line) return a.loc.line < b.loc.line;
            return a.loc.column < b.loc.column;
        });
        for (const auto& d : sorted)
            os << file << ':' << d.loc.line << ':' << d.loc.column << ": error: " << d.message << '\n';
    }

private:
    std::vector<Diagnostic> list_;
};

} // namespace tiny
