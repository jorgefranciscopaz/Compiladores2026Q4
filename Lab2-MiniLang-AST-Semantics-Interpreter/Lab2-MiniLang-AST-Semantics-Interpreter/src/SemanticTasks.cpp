#include "Semantic.hpp"
#include "Diagnostic.hpp"

namespace minilang
{
    void Semantic::declare(const std::string &name, Symbol sym, SourceLocation loc, const char *duplicate)
    {
        auto &current = scopes_.back();
        if (current.count(name))
            semanticError(loc, duplicate, "duplicate declaration in this scope");
        current.emplace(name, sym);
    }

    const Symbol *Semantic::lookup(const std::string &name) const
    {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it)
        {
            auto found = it->find(name);
            if (found != it->end())
            {
                return &found->second;
            }
        }
        return nullptr;
    }

    void Semantic::condition(const Expr &e)
    {
        if (expression(e) != TypeKind::Bool)
        {
            semanticError(e.loc(), "S10", "condition must be boolean");
        }
    }

    TypeKind Semantic::call(const CallExpr &c, bool valueRequired)
    {
        const auto *sym = lookup(c.callee);
        if (!sym)
        {
            semanticError(c.loc(), "S01", "undeclared identifier");
        }
        if (!sym->function)
        {
            semanticError(c.loc(), "S12", "not a function");
        }

        const auto &params = sym->function->params;
        if (c.args.size() != params.size())
        {
            semanticError(c.loc(), "S13", "wrong number of arguments");
        }
        for (std::size_t i = 0; i < c.args.size(); ++i)
        {
            if (expression(*c.args[i]) != params[i]->type)
            {
                semanticError(c.args[i]->loc(), "S14", "argument type mismatch");
            }
        }
        if (valueRequired && sym->type == TypeKind::Void)
        {
            semanticError(c.loc(), "S15", "void function used as value");
        }
        return sym->type;
    }

    void Semantic::checkReturn(const Return &r)
    {
        if (!returnType_)
        {
            semanticError(r.loc(), "S18", "return statement outside of function");
        }
        if (!r.value)
        {
            if (*returnType_ != TypeKind::Void)
            {
                semanticError(r.loc(), "S17", "return statement missing value");
            }
            return;
        }

        if (returnType_ == TypeKind::Void || expression(*r.value) != *returnType_)
        {
            semanticError(r.loc(), "S16", "incompatible return value");
        }
    }
} // namespace minilang
