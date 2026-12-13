// AST of the Tiny language (Tutorial 4).
//
//   Node
//   ├── Expr      IntLiteral BoolLiteral Ident UnaryExpr BinaryExpr CondExpr
//   ├── Stmt      VarDecl Assign Print If While Break Block
//   └── Program   the root: the list of top-level statements
//
// Two styles of operation live side by side in this file:
//   * dump()   is a virtual method (pattern A): every node knows how to print itself.
//   * accept() is the hook for visitors (pattern B): see Visitor.hpp.
//
// Location of each node (what loc() returns):
//   literals and Ident  -> the token itself
//   UnaryExpr           -> the operator ('-' or '!')
//   BinaryExpr          -> the first token of the left operand
//   CondExpr            -> the first token of the condition
//   VarDecl, Assign     -> the variable name
//   Print, If, While, Break -> the keyword
//   Block               -> the '{'
#pragma once
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>
#include "SourceLocation.hpp"
#include "Visitor.hpp"

namespace tiny {

// ---------------------------------------------------------------- types
// Error is the special type that stops error cascades (slide 26).
enum class Type { Int, Bool, Error };

inline const char* toString(Type t) {
    switch (t) {
        case Type::Int:   return "int";
        case Type::Bool:  return "bool";
        case Type::Error: return "error";
    }
    return "?";
}

enum class UnaryOp { Neg, Not };
enum class BinaryOp { Add, Sub, Mul, Div, Lt, Le, Gt, Ge, Eq, Ne };

inline const char* toString(UnaryOp op) { return op == UnaryOp::Neg ? "-" : "!"; }

inline const char* toString(BinaryOp op) {
    static const char* names[] = {"+", "-", "*", "/", "<", "<=", ">", ">=", "==", "!="};
    return names[static_cast<int>(op)];
}

inline std::ostream& pad(std::ostream& os, int n) {
    return os << std::string(static_cast<std::size_t>(n), ' ');
}

// ---------------------------------------------------------------- base classes
class Node {
public:
    virtual ~Node() = default;
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    SourceLocation loc() const { return loc_; }

    // Pattern B: calls v.visit(*this) with the real class of the node.
    virtual void accept(Visitor& v) const = 0;

    // Pattern A: prints the subtree. With types = true, every expression also
    // prints its decoration (": int", ": bool", ": error", or ": ?" if empty).
    virtual void dump(std::ostream& os, int indent, bool types) const = 0;

protected:
    explicit Node(SourceLocation loc) : loc_(loc) {}

private:
    SourceLocation loc_;
};

class Expr : public Node {
public:
    // Decoration written by the type checker (Step 2a). Empty until then.
    // It is `mutable` because the checker visits a const tree: the type is an
    // annotation on the node, not part of the tree's structure.
    mutable std::optional<Type> type;

protected:
    using Node::Node;

    void line(std::ostream& os, int indent, bool types, const std::string& label) const {
        pad(os, indent) << label;
        if (types) os << " : " << (type ? toString(*type) : "?");
        os << '\n';
    }
};

class Stmt : public Node {
protected:
    using Node::Node;
};

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

// ---------------------------------------------------------------- expressions
class IntLiteral final : public Expr {
public:
    const int value;

    IntLiteral(SourceLocation loc, int value) : Expr(loc), value(value) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        line(os, indent, types, "Int " + std::to_string(value));
    }
};

class BoolLiteral final : public Expr {
public:
    const bool value;

    BoolLiteral(SourceLocation loc, bool value) : Expr(loc), value(value) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        line(os, indent, types, value ? "Bool true" : "Bool false");
    }
};

// A variable used as a value (a "read" of the variable).
class Ident final : public Expr {
public:
    const std::string name;

    Ident(SourceLocation loc, std::string name) : Expr(loc), name(std::move(name)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        line(os, indent, types, "Ident " + name);
    }
};

class UnaryExpr final : public Expr {
public:
    const UnaryOp op;
    const ExprPtr operand;

    UnaryExpr(SourceLocation loc, UnaryOp op, ExprPtr operand)
        : Expr(loc), op(op), operand(std::move(operand)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        line(os, indent, types, std::string("Unary ") + toString(op));
        operand->dump(os, indent + 2, types);
    }
};

class BinaryExpr final : public Expr {
public:
    const BinaryOp op;
    const ExprPtr left;
    const ExprPtr right;

    BinaryExpr(SourceLocation loc, BinaryOp op, ExprPtr left, ExprPtr right)
        : Expr(loc), op(op), left(std::move(left)), right(std::move(right)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        line(os, indent, types, std::string("Binary ") + toString(op));
        left->dump(os, indent + 2, types);
        right->dump(os, indent + 2, types);
    }
};

// cond ? thenExpr : elseExpr
class CondExpr final : public Expr {
public:
    const ExprPtr cond;
    const ExprPtr thenExpr;
    const ExprPtr elseExpr;

    CondExpr(SourceLocation loc, ExprPtr cond, ExprPtr thenExpr, ExprPtr elseExpr)
        : Expr(loc), cond(std::move(cond)), thenExpr(std::move(thenExpr)),
          elseExpr(std::move(elseExpr)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        line(os, indent, types, "Cond");
        cond->dump(os, indent + 2, types);
        thenExpr->dump(os, indent + 2, types);
        elseExpr->dump(os, indent + 2, types);
    }
};

// ---------------------------------------------------------------- statements
class Block final : public Stmt {
public:
    const std::vector<StmtPtr> stmts;

    Block(SourceLocation loc, std::vector<StmtPtr> stmts) : Stmt(loc), stmts(std::move(stmts)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        pad(os, indent) << "Block\n";
        for (const auto& s : stmts) s->dump(os, indent + 2, types);
    }
};

// var name = init;   (the type of the variable is inferred from init)
class VarDecl final : public Stmt {
public:
    const std::string name;
    const ExprPtr init;

    VarDecl(SourceLocation loc, std::string name, ExprPtr init)
        : Stmt(loc), name(std::move(name)), init(std::move(init)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        pad(os, indent) << "VarDecl " << name << '\n';
        init->dump(os, indent + 2, types);
    }
};

// name = value;
class Assign final : public Stmt {
public:
    const std::string name;
    const ExprPtr value;

    Assign(SourceLocation loc, std::string name, ExprPtr value)
        : Stmt(loc), name(std::move(name)), value(std::move(value)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        pad(os, indent) << "Assign " << name << '\n';
        value->dump(os, indent + 2, types);
    }
};

class Print final : public Stmt {
public:
    const ExprPtr value;

    Print(SourceLocation loc, ExprPtr value) : Stmt(loc), value(std::move(value)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        pad(os, indent) << "Print\n";
        value->dump(os, indent + 2, types);
    }
};

class If final : public Stmt {
public:
    const ExprPtr cond;
    const std::unique_ptr<Block> thenBlock;
    const std::unique_ptr<Block> elseBlock;   // nullptr when there is no else

    If(SourceLocation loc, ExprPtr cond, std::unique_ptr<Block> thenBlock,
       std::unique_ptr<Block> elseBlock)
        : Stmt(loc), cond(std::move(cond)), thenBlock(std::move(thenBlock)),
          elseBlock(std::move(elseBlock)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        pad(os, indent) << "If\n";
        cond->dump(os, indent + 2, types);
        thenBlock->dump(os, indent + 2, types);
        if (elseBlock) elseBlock->dump(os, indent + 2, types);
    }
};

class While final : public Stmt {
public:
    const ExprPtr cond;
    const std::unique_ptr<Block> body;

    While(SourceLocation loc, ExprPtr cond, std::unique_ptr<Block> body)
        : Stmt(loc), cond(std::move(cond)), body(std::move(body)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        pad(os, indent) << "While\n";
        cond->dump(os, indent + 2, types);
        body->dump(os, indent + 2, types);
    }
};

class Break final : public Stmt {
public:
    explicit Break(SourceLocation loc) : Stmt(loc) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool) const override {
        pad(os, indent) << "Break\n";
    }
};

// ---------------------------------------------------------------- root
class Program final : public Node {
public:
    const std::vector<StmtPtr> stmts;

    explicit Program(std::vector<StmtPtr> stmts) : Node(SourceLocation{}), stmts(std::move(stmts)) {}

    void accept(Visitor& v) const override { v.visit(*this); }
    void dump(std::ostream& os, int indent, bool types) const override {
        pad(os, indent) << "Program\n";
        for (const auto& s : stmts) s->dump(os, indent + 2, types);
    }
};

} // namespace tiny
