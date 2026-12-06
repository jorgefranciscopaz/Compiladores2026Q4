// Patrón MÉTODOS VIRTUALES: cada nodo implementa su propio dump().
// La operación vive DENTRO de cada clase (a diferencia del Visitor).
#include "Node.hpp"
#include <string>

// Sangría: 2 espacios por nivel
static void pad(std::ostream &out, int indent) { out << std::string(indent * 2, ' '); }

// Imprime un hijo un nivel más adentro (ignora punteros nulos)
static void child(const Node *n, std::ostream &out, int indent)
{
    if (n)
        n->dump(out, indent + 1);
}

void IntLiteral::dump(std::ostream &out, int indent) const
{
    pad(out, indent);
    out << "IntLiteral(" << value << ")\n";
}

void BoolLiteral::dump(std::ostream &out, int indent) const
{
    pad(out, indent);
    out << "BoolLiteral(" << (value ? "true" : "false") << ")\n";
}

void IdentExpr::dump(std::ostream &out, int indent) const
{
    pad(out, indent);
    out << "IdentExpr(" << name << ")\n";
}

void UnaryExpr::dump(std::ostream &out, int indent) const
{
    pad(out, indent);
    out << "UnaryExpr(" << toString(op) << ")\n";
    child(operand.get(), out, indent);
}

void BinaryExpr::dump(std::ostream &out, int indent) const
{
    pad(out, indent);
    out << "BinaryExpr(" << toString(op) << ")\n";
    child(left.get(), out, indent);
    child(right.get(), out, indent);
}

void CallExpr::dump(std::ostream &out, int indent) const
{
    pad(out, indent);
    out << "CallExpr\n";
    child(callee.get(), out, indent);
    for (const auto &arg : args)
        child(arg.get(), out, indent);
}

void Assign::dump(std::ostream &out, int indent) const
{
    pad(out, indent);
    out << "Assign(" << name << ")\n";
    child(value.get(), out, indent);
}

void Program::dump(std::ostream &out, int indent) const
{
    pad(out, indent);
    out << "Program\n";
    for (const auto &s : stmts)
        child(s.get(), out, indent);
}
