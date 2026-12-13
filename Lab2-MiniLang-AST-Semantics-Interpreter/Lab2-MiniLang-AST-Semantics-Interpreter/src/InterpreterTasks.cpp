#include "Interpreter.hpp"
#include "Diagnostic.hpp"
#include <stdexcept>

namespace minilang
{
    void Environment::assign(const std::string &name, Value value, SourceLocation loc)
    {
        for (Environment *scope = this; scope; scope = scope->parent)
        {
            auto it = scope->locals.find(name);
            if (it != scope->locals.end())
            {
                it->second = value;
                return;
            }
        }
        throw std::logic_error("assign to undeclared variable " + name);
    }

    Value Interpreter::logical(const BinaryExpr &b, Environment &env)
    {
        bool left = std::get<bool>(eval(*b.left, env));
        if (b.op == BinaryOp::And && !left)
            return false;
        if (b.op == BinaryOp::Or && left)
            return true;
        return std::get<bool>(eval(*b.right, env));
    }

    ExecResult Interpreter::blockContents(const Block &b, Environment &env)
    {
        for (const auto &stmt : b.stmts)
        {
            ExecResult result = execute(*stmt, env);
            if (result.flow == Flow::Return)
                return result;
        }
        return {};
    }
} // namespace minilang
