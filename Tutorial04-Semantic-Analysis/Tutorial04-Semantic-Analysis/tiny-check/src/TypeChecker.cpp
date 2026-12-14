#include "TypeChecker.hpp"
#include "Todo.hpp"

namespace tiny {

void TypeChecker::checkProgram(const Program& program) {
    program.accept(*this);
}

Type TypeChecker::check(const Expr& e) {
    e.accept(*this);   // runs the visit() of e's real class; it sets result_
    e.type = result_;  // decorate the node with its type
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
    auto it = symbols_.find(e.name);
    if(it == symbols_.end()){
        diags_.error(e.loc(), "undeclared variable '" + e.name + "'");
        result_ = Type::Error;
        return;
    }
    result_ = it->second.type;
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
    bool condOk = requireBool(*e.cond, "'?:'");
    Type thenType = check(*e.thenExpr);
    Type elseType = check(*e.elseExpr);

    if(thenType == Type::Error || elseType == Type::Error){
        result_ = Type::Error;
        return;
    }

    if(thenType != elseType){
        diags_.error(e.elseExpr->loc(),
        std::string("branches of '?:' have different types: '") + 
            toString(thenType) + "' and '" + toString(elseType) + "'");
        result_ = Type::Error;
        return;
    }

    result_ = condOk ? thenType : Type::Error;
}

// statements

void TypeChecker::visit([[maybe_unused]] const VarDecl& s) {
    Type t = check(*s.init);
    auto it = symbols_.find(s.name);
    if(it != symbols_.end()){
        diags_.error(s.loc(), "'" + s.name + "' was already declared at " +
            toString(it->second.declaredAt));
            return;
    }
    symbols_[s.name] = Symbol{t, s.loc()};
}

void TypeChecker::visit([[maybe_unused]] const Assign& s) {
    Type valueType = check(*s.value);
    auto it = symbols_.find(s.name);
    if(it == symbols_.end()){
        diags_.error(s.loc(), "undeclared variable '" + s.name + "'");
        return;
    }

    Type varType = it->second.type;

    if(valueType != Type::Error && varType != Type::Error && valueType != varType){
        diags_.error(s.loc(), std::string("cannot assign '") + toString(valueType) + 
            "' to '" + s.name + "' of type '" + toString(varType) + "'");
    }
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
    ++loopDepth_;
    s.body->accept(*this);
    --loopDepth_;
}

void TypeChecker::visit([[maybe_unused]] const Break& s) {
    if(loopDepth_ == 0){
        diags_.error(s.loc(), "'break' outside of a loop");
    }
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
