#pragma once
#include <stdexcept>
#include <string>

namespace tiny {

// Thrown by the parts of the starter that you still have to write.
// The driver prints "TODO: <what>" and exits with code 4.
class TodoError : public std::logic_error {
public:
    using std::logic_error::logic_error;
};

[[noreturn]] inline void todo(const std::string& what) {
    throw TodoError(what);
}

} // namespace tiny
