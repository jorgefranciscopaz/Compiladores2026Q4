// The Visitor interface (pattern B of the slides, "double dispatch").
//
// An operation on the AST is a class that implements this interface. The node
// classes never change when you add an operation: each node only has an
// accept() method that calls the visit() overload for its own class.
#pragma once

namespace tiny {

// Forward declarations: visit() only needs references to the node classes.
class IntLiteral;
class BoolLiteral;
class Ident;
class UnaryExpr;
class BinaryExpr;
class CondExpr;
class VarDecl;
class Assign;
class Print;
class If;
class While;
class Break;
class Block;
class Program;

class Visitor {
public:
    virtual ~Visitor() = default;

    // One overload per concrete node class.
    virtual void visit(const IntLiteral&) = 0;
    virtual void visit(const BoolLiteral&) = 0;
    virtual void visit(const Ident&) = 0;
    virtual void visit(const UnaryExpr&) = 0;
    virtual void visit(const BinaryExpr&) = 0;
    virtual void visit(const CondExpr&) = 0;
    virtual void visit(const VarDecl&) = 0;
    virtual void visit(const Assign&) = 0;
    virtual void visit(const Print&) = 0;
    virtual void visit(const If&) = 0;
    virtual void visit(const While&) = 0;
    virtual void visit(const Break&) = 0;
    virtual void visit(const Block&) = 0;
    virtual void visit(const Program&) = 0;
};

} // namespace tiny
