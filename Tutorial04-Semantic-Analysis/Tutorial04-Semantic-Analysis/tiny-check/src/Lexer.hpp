#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include "SourceLocation.hpp"

namespace tiny {

enum class Tok {
    Int, Ident,
    // keywords
    Var, Print, If, Else, While, Break, True, False,
    // operators and punctuation
    Plus, Minus, Star, Slash, Lt, Le, Gt, Ge, EqEq, NotEq, Not, Question, Colon,
    Assign, LParen, RParen, LBrace, RBrace, Semicolon,
    Eof
};

struct Token {
    Tok kind;
    std::string text;
    SourceLocation loc;
};

// Thrown by the lexer and by the parser. The driver prints it and exits with code 1.
class SyntaxError : public std::runtime_error {
public:
    SyntaxError(SourceLocation loc, const std::string& message)
        : std::runtime_error(message), loc(loc) {}
    SourceLocation loc;
};

class Lexer {
public:
    explicit Lexer(std::string source) : src_(std::move(source)) {}

    // Returns the next token; Tok::Eof at the end (and on every call after it).
    Token next();

private:
    char peek(std::size_t ahead = 0) const;
    char get();

    std::string src_;
    std::size_t pos_ = 0;
    int line_ = 1;
    int column_ = 1;
};

} // namespace tiny
