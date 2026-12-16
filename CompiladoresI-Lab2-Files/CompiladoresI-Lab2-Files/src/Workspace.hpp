#pragma once
#include "Lexer.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace minilang {
struct Diagnostic : std::runtime_error {
    std::string rule;
    SourceLocation loc;
    Diagnostic(std::string id, SourceLocation pos, const char* message)
        : std::runtime_error(message), rule(std::move(id)), loc(pos) {}
};
using Value = std::variant<std::int32_t, bool>;
enum class Type { Int, Bool };
enum class Op { Integer, Boolean, Name, Neg, Add, Mul, Div, Less, And, Or, Choice };
struct Expr;
using ExprPtr = std::unique_ptr<Expr>;
struct Expr {
    Op op; SourceLocation loc;
    Value value{}; std::string name;
    ExprPtr left, right, other; // Choice: condición, rama verdadera y rama falsa.
};
ExprPtr choice(SourceLocation, ExprPtr condition, ExprPtr yes, ExprPtr no);
std::string dump(const Expr&);

enum class Kind { Block, Declare, Assign, Pair, Print, If, While, For, Return, Continue };
struct Target { std::string name; SourceLocation loc; };
struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;
struct Stmt {
    Kind kind; SourceLocation loc;
    std::array<Target, 2> targets;
    std::array<ExprPtr, 2> rhs;       // Assign/Pair: valores en orden textual.
    Type declared = Type::Int;
    ExprPtr expr;                    // Condición, valor de print o return (opcional).
    std::vector<StmtPtr> statements; // Block
    StmtPtr body, otherwise, init, update;
};
class Parser {
public:
    explicit Parser(Lexer& lexer) : lexer_(lexer), current_(lexer.nextToken()) {}
    ExprPtr parse();                 // Una expresión seguida de EOF.
    StmtPtr parseStatement();        // Una sentencia seguida de EOF.
private:
    Token take(); Token require(Tok); bool accept(Tok);
    ExprPtr parseConditional();      // Tarea 1
    ExprPtr parseOr(); ExprPtr parseAnd(); ExprPtr comparison(); ExprPtr sum();
    ExprPtr product(); ExprPtr unary(); ExprPtr primary();
    StmtPtr statement(); StmtPtr block(); StmtPtr assignment(bool pairAllowed); StmtPtr declaration();
    Lexer& lexer_; Token current_;
};

template<typename T> struct Frame {
    Frame* parent = nullptr;
    std::unordered_map<std::string, T> locals{};
    T& resolve(const Target& t) {
        for (auto* f = this; f; f = f->parent) {
            auto it = f->locals.find(t.name);
            if (it != f->locals.end()) return it->second;
        }
        throw Diagnostic("S01", t.loc, "nombre no declarado");
    }
};
using Scope = Frame<Type>;
using Env = Frame<Value>;
class Analyzer {
public:
    // La sentencia está dentro de una función; nullopt representa un resultado void.
    void check(const Stmt&, Scope&, std::optional<Type> result = std::nullopt) const;
private:
    Type typeOf(const Expr&, Scope&) const;
    void checkPair(const Stmt&, Scope&) const; // Tarea 2
    void visit(const Stmt&, Scope&, std::optional<Type>, int loopDepth) const;
};
enum class Flow { Normal, Return, Continue };
struct Result { Flow flow = Flow::Normal; std::optional<Value> value{}; };
class Interpreter {
public:
    explicit Interpreter(std::ostream& out) : out_(out) {}
    Result exec(const Stmt&, Env&);
    const std::vector<std::string>& reads() const { return reads_; }
private:
    Value eval(const Expr&, Env&);
    void execPair(const Stmt&, Env&); // Tarea 2
    Result blockContents(const Stmt&, Env&); // Tarea 3: ámbito del bloque ya abierto.
    Result loop(const Stmt&, Env&);          // Tarea 3: ámbito de cabecera ya abierto.
    std::ostream& out_; std::vector<std::string> reads_;
};
} // namespace minilang
