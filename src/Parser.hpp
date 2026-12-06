#pragma once

#include <stdexcept>
#include <string>
#include "Lexer.hpp"
#include "Node.hpp"

// Syntax error with the position of the offending token.
class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& msg, int ln, int col)
        : std::runtime_error(msg), line(ln), column(col)
    {}

    int line;
    int column;
};


class Parser {
public:
    Parser(Lexer& lexer);

    // Parses the whole input and returns the AST. Throws ParseError if the input is invalid.
    ProgramPtr parse();

private:
    ProgramPtr program();
    StmtPtr assign();
    ExprPtr expr();
    ExprPtr term();
    ExprPtr factor();

    SourceLoc locOf(const Token &t) const { return {t.line, t.column}; } //Para pasarle el SourceLoc a los nodos del AST

    void nextToken();
    void expect(TokenId expected, const std::string& message);
    ParseError error(const std::string& message) const;
    static std::string describe(const Token& tok);

    Lexer& lexer;
    Token token;
};
