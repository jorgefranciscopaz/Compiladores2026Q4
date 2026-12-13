#include "TypeChecker.hpp"
#include "Todo.hpp"

namespace tiny {

void TypeChecker::checkProgram(const Program& program) {
    program.accept(*this);
}

Type TypeChecker::check(const Expr& e) {
    e.accept(*this);   // runs the visit() of e's real class; it sets result_
    // TODO Step 2a: decorate the node with the type that was just computed.
    return result_;
}

bool TypeChecker::requireBool(const Expr& cond, const std::string& construct) {
    Type t = check(cond);
    if (t == Type::Bool) return true;
    if (t != Type::Error)
        diags_.error(cond.loc(), "condition of " + construct + " must be 'bool', got '" +
                                     toString(t) + "'");
    return false;
}

// expressions

void TypeChecker::visit(const IntLiteral&) {
    result_ = Type::Int;
}

void TypeChecker::visit(const BoolLiteral&) {
    result_ = Type::Bool;
}

void TypeChecker::visit([[maybe_unused]] const Ident& e) {
    // TODO Step 2b: look the name up in symbols_.
    todo("Step 2b: TypeChecker::visit(const Ident&)");
}

void TypeChecker::visit(const UnaryExpr& e) {
    Type operand = check(*e.operand);
    Type needed = e.op == UnaryOp::Neg ? Type::Int : Type::Bool;
    if (operand == Type::Error) {
        result_ = Type::Error;                       // already reported: stay silent
    } else if (operand != needed) {
        diags_.error(e.loc(), std::string("operator '") + toString(e.op) + "' requires " +
                                  (needed == Type::Int ? "an 'int'" : "a 'bool'") +
                                  " operand, got '" + toString(operand) + "'");
        result_ = Type::Error;
    } else {
        result_ = needed;
    }
}

void TypeChecker::visit(const BinaryExpr& e) {
    Type left = check(*e.left);      // premise 1: the type of the left child
    Type right = check(*e.right);    // premise 2: the type of the right child
    if (left == Type::Error || right == Type::Error) {
        result_ = Type::Error;       // no cascades: the cause was reported already
        return;
    }

    const std::string op = toString(e.op);
    const std::string got = ", got '" + std::string(toString(left)) + "' and '" + toString(right) + "'";
    switch (e.op) {
        case BinaryOp::Add:
        case BinaryOp::Sub:
        case BinaryOp::Mul:
        case BinaryOp::Div:
            if (left == Type::Int && right == Type::Int) {
                result_ = Type::Int;
                return;
            }
            break;
        case BinaryOp::Lt:
        case BinaryOp::Le:
        case BinaryOp::Gt:
        case BinaryOp::Ge:
            if (left == Type::Int && right == Type::Int) {
                result_ = Type::Bool;
                return;
            }
            break;
        case BinaryOp::Eq:
        case BinaryOp::Ne:
            if (left == right) {
                result_ = Type::Bool; return;
            }
            diags_.error(e.loc(), "operator '" + op + "' requires operands of the same type" + got);
            result_ = Type::Error;
            return;
    }
    diags_.error(e.loc(), "operator '" + op + "' requires 'int' operands" + got);
    result_ = Type::Error;
}

void TypeChecker::visit([[maybe_unused]] const CondExpr& e) {
    // TODO Step 3: the typing rule T-COND.
    todo("Step 3: TypeChecker::visit(const CondExpr&)");
}

// statements

void TypeChecker::visit([[maybe_unused]] const VarDecl& s) {
    // TODO Step 2b: check the initializer, then declare the variable.
    todo("Step 2b: TypeChecker::visit(const VarDecl&)");
}

void TypeChecker::visit([[maybe_unused]] const Assign& s) {
    // TODO Step 2c: the typing rule T-ASSIGN.
    todo("Step 2c: TypeChecker::visit(const Assign&)");
}

void TypeChecker::visit(const Print& s) {
    check(*s.value);                 // print accepts an int or a bool
}

void TypeChecker::visit(const If& s) {
    requireBool(*s.cond, "'if'");
    s.thenBlock->accept(*this);
    if (s.elseBlock) s.elseBlock->accept(*this);
}

void TypeChecker::visit(const While& s) {
    requireBool(*s.cond, "'while'");
    // TODO Step 4: the body is inside one more loop.
    s.body->accept(*this);
}

void TypeChecker::visit([[maybe_unused]] const Break& s) {
    // TODO Step 4: 'break' is only valid inside a loop.
    todo("Step 4: TypeChecker::visit(const Break&)");
}

void TypeChecker::visit(const Block& b) {
    for (const auto& stmt : b.stmts) {
        stmt->accept(*this);
    }
}

void TypeChecker::visit(const Program& p) {
    for (const auto& stmt : p.stmts) {
        stmt->accept(*this);
    }
}

} // namespace tiny
