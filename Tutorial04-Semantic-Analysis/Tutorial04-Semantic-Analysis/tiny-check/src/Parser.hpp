// Recursive-descent parser for Tiny (Tutorial 4). It builds the AST.
//
//   program    -> stmt* EOF
//   stmt       -> "var" IDENT "=" expr ";"
//               | IDENT "=" expr ";"
//               | "print" expr ";"
//               | "if" "(" expr ")" block [ "else" block ]
//               | "while" "(" expr ")" block
//               | "break" ";"
//               | block
//   block      -> "{" stmt* "}"
//   expr       -> equality [ "?" expr ":" expr ]
//   equality   -> relational ( ( "==" | "!=" ) relational )*
//   relational -> additive ( ( "<" | "<=" | ">" | ">=" ) additive )*
//   additive   -> term ( ( "+" | "-" ) term )*
//   term       -> unary ( ( "*" | "/" ) unary )*
//   unary      -> ( "-" | "!" ) unary | primary
//   primary    -> INT | "true" | "false" | IDENT | "(" expr ")"
#pragma once
#include <memory>
#include <string>
#include "Ast.hpp"
#include "Lexer.hpp"

namespace tiny {

class Parser {
public:
    explicit Parser(Lexer& lexer);

    // Throws SyntaxError on the first syntax error.
    std::unique_ptr<Program> parseProgram();

private:
    StmtPtr statement();
    std::unique_ptr<Block> block();
    ExprPtr expression();
    ExprPtr equality();
    ExprPtr relational();
    ExprPtr additive();
    ExprPtr term();
    ExprPtr unary();
    ExprPtr primary();

    bool at(Tok kind) const { return current_.kind == kind; }
    Token advance();                               // consumes and returns the current token
    Token expect(Tok kind, const std::string& what);
    [[noreturn]] void fail(const std::string& expected) const;

    Lexer& lexer_;
    Token current_;
};

} // namespace tiny
