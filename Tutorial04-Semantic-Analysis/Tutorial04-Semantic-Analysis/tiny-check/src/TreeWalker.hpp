// A visitor with a default traversal: every visit() visits the children of
// the node, in source order, and does nothing else.
//
// Derive from TreeWalker when your operation only cares about a few node
// classes: override those visit() methods and inherit the rest.
#pragma once
#include "Ast.hpp"

namespace tiny {

class TreeWalker : public Visitor {
public:
    void visit(const IntLiteral&) override {}
    void visit(const BoolLiteral&) override {}
    void visit(const Ident&) override {}

    void visit(const UnaryExpr& e) override { e.operand->accept(*this); }

    void visit(const BinaryExpr& e) override {
        e.left->accept(*this);
        e.right->accept(*this);
    }

    void visit(const CondExpr& e) override {
        e.cond->accept(*this);
        e.thenExpr->accept(*this);
        e.elseExpr->accept(*this);
    }

    void visit(const VarDecl& s) override { s.init->accept(*this); }
    void visit(const Assign& s) override { s.value->accept(*this); }
    void visit(const Print& s) override { s.value->accept(*this); }

    void visit(const If& s) override {
        s.cond->accept(*this);
        s.thenBlock->accept(*this);
        if (s.elseBlock) s.elseBlock->accept(*this);
    }

    void visit(const While& s) override {
        s.cond->accept(*this);
        s.body->accept(*this);
    }

    void visit(const Break&) override {}

    void visit(const Block& b) override {
        for (const auto& s : b.stmts) s->accept(*this);
    }

    void visit(const Program& p) override {
        for (const auto& s : p.stmts) s->accept(*this);
    }
};

} // namespace tiny
