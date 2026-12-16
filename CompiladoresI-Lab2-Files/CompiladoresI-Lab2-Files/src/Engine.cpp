#include "Workspace.hpp"
#include <limits>

namespace minilang {
Type Analyzer::typeOf(const Expr& e, Scope& scope) const {
    using enum Op;
    switch (e.op) {
    case Integer: return Type::Int;
    case Boolean: return Type::Bool;
    case Name: return scope.resolve({e.name, e.loc});
    case Neg:
        if (typeOf(*e.left, scope) != Type::Int) throw Diagnostic("S09", e.loc, "se esperaba int");
        return Type::Int;
    case Choice: {
        if (typeOf(*e.left, scope) != Type::Bool) throw Diagnostic("S10", e.left->loc, "condición no booleana");
        auto yes = typeOf(*e.right, scope);
        if (typeOf(*e.other, scope) != yes) throw Diagnostic("S22", e.loc, "ramas incompatibles");
        return yes;
    }
    default: {
        auto left = typeOf(*e.left, scope); auto right = typeOf(*e.right, scope);
        bool logic = e.op == And || e.op == Or; auto wanted = logic ? Type::Bool : Type::Int;
        if (left != wanted || right != wanted)
            throw Diagnostic(logic ? "S08" : e.op == Less ? "S06" : "S05", e.loc, "operandos incompatibles");
        return logic || e.op == Less ? Type::Bool : Type::Int;
    }
    }
}
void Analyzer::check(const Stmt& s, Scope& scope, std::optional<Type> result) const {
    visit(s, scope, result, 0);
}
void Analyzer::visit(const Stmt& s, Scope& scope, std::optional<Type> result, int depth) const {
    auto cond = [&](Scope& sc) {
        if (s.expr && typeOf(*s.expr, sc) != Type::Bool) throw Diagnostic("S10", s.expr->loc, "condición no booleana");
    };
    using enum Kind;
    switch (s.kind) {
    case Declare:
        if (s.rhs[0] && typeOf(*s.rhs[0], scope) != s.declared) throw Diagnostic("S03", s.loc, "inicializador incompatible");
        if (!scope.locals.emplace(s.targets[0].name, s.declared).second) throw Diagnostic("S02", s.loc, "nombre duplicado");
        break;
    case Assign: {
        auto dest = scope.resolve(s.targets[0]);
        if (typeOf(*s.rhs[0], scope) != dest) throw Diagnostic("S04", s.loc, "tipo incompatible");
        break;
    }
    case Pair: checkPair(s, scope); break;
    case Print: typeOf(*s.expr, scope); break;
    case Block: { Scope inner{&scope}; for (auto& c : s.statements) visit(*c, inner, result, depth); break; }
    case If: cond(scope); visit(*s.body, scope, result, depth);
        if (s.otherwise) visit(*s.otherwise, scope, result, depth);
        break;
    case While: case For: {
        Scope header{&scope}; if (s.init) visit(*s.init, header, result, depth);
        cond(header); if (s.update) visit(*s.update, header, result, depth);
        visit(*s.body, header, result, depth+1); break;
    }
    case Continue: if (!depth) throw Diagnostic("S21", s.loc, "continue fuera de ciclo"); break;
    case Return:
        if (!s.expr && result) throw Diagnostic("S17", s.loc, "falta valor");
        if (s.expr && typeOf(*s.expr, scope) != result) throw Diagnostic("S16", s.loc, "retorno incompatible");
        break;
    }
}
Value Interpreter::eval(const Expr& e, Env& env) {
    using enum Op;
    if (e.op == Integer || e.op == Boolean) return e.value;
    if (e.op == Name) { reads_.push_back(e.name); return env.resolve({e.name, e.loc}); }
    auto l = eval(*e.left, env);
    if (e.op == Choice) return eval(std::get<bool>(l) ? *e.right : *e.other, env);
    if (e.op == And) return std::get<bool>(l) && std::get<bool>(eval(*e.right, env));
    if (e.op == Or) return std::get<bool>(l) || std::get<bool>(eval(*e.right, env));
    int64_t n = std::get<int32_t>(l);
    if (e.op == Neg) n = -n;
    else {
        int64_t r = std::get<int32_t>(eval(*e.right, env));
        if (e.op == Less) return n < r;
        if (e.op == Add) n += r;
        else if (e.op == Mul) n *= r;
        else { if (!r) throw Diagnostic("R01", e.loc, "división entre cero"); n /= r; }
    }
    if (n < std::numeric_limits<int32_t>::min() || n > std::numeric_limits<int32_t>::max())
        throw Diagnostic("R04", e.loc, "entero fuera de rango");
    return static_cast<int32_t>(n);
}
Result Interpreter::exec(const Stmt& s, Env& env) {
    using enum Kind;
    switch (s.kind) {
    case Block: { Env child{&env}; return blockContents(s, child); }
    case While: case For: { Env header{&env}; return loop(s, header); }
    case Continue: return {Flow::Continue, {}};
    case Return: return {Flow::Return, s.expr ? std::optional{eval(*s.expr, env)} : std::nullopt};
    case If: if (std::get<bool>(eval(*s.expr, env))) return exec(*s.body, env);
        if (s.otherwise) return exec(*s.otherwise, env);
        break;
    case Declare: env.locals[s.targets[0].name] = s.rhs[0] ? eval(*s.rhs[0], env) :
        (s.declared == Type::Int ? Value{int32_t{0}} : Value{false}); break;
    case Assign: env.resolve(s.targets[0]) = eval(*s.rhs[0], env); break;
    case Pair: execPair(s, env); break;
    case Print: {
        auto v = eval(*s.expr, env);
        if (auto n = std::get_if<int32_t>(&v)) out_ << *n; else out_ << (std::get<bool>(v) ? "true" : "false");
        out_ << '\n'; break;
    }
    }
    return {};
}
} // namespace minilang
