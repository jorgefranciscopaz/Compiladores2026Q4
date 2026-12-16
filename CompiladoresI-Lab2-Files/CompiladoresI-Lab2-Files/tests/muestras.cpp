#include "Workspace.hpp"
#include <iostream>
#include <sstream>
using namespace minilang;
namespace {
void expect(bool ok, const char* what) { if (!ok) throw std::logic_error(what); }
ExprPtr expression(std::string source) {
    std::istringstream input(source); Lexer l(input); return Parser(l).parse();
}
StmtPtr statement(std::string source) {
    std::istringstream input(source); Lexer l(input); return Parser(l).parseStatement();
}
void ast() {
    auto e = expression(" (a) ? b : c ? d : e");
    expect(dump(*e) == "(?: a b (?: c d e))", "agrupación");
    expect(e->loc.column == 2 && e->left->loc.column == 3, "posición");
    try { expression("a ? b"); }
    catch (const Diagnostic& d) { if (d.rule == "P01" && d.loc.column == 6) return; throw; }
    throw std::logic_error("faltó P01");
}
void sem() {
    Scope sc{nullptr, {{"x",Type::Int},{"y",Type::Int}}}; Env env{nullptr, {{"x",3},{"y",8}}};
    auto pair = statement("x, y = y, x;"); Analyzer a; a.check(*pair, sc);
    std::ostringstream out; Interpreter i(out); i.exec(*pair, env);
    for (auto source : {"print x;", "print y;"}) i.exec(*statement(source), env);
    expect(out.str() == "8\n3\n", "el intercambio debe imprimir 8 y luego 3");
    try { a.check(*statement("x, y = 1, false;"), sc); }
    catch (const Diagnostic& d) { if (d.rule == "S04" && d.loc.column == 4) return; throw; }
    throw std::logic_error("faltó S04");
}
void runtime() {
    auto s = statement("{ for (int i = 0; i < 3; i = i + 1) { if (i < 2) { continue; } print i; } print 9; }");
    Scope sc; Env env; Analyzer{}.check(*s, sc); std::ostringstream out;
    auto r = Interpreter(out).exec(*s, env);
    expect(out.str() == "2\n9\n" && r.flow == Flow::Normal && !r.value, "se esperaba 2 y luego 9");
}
}
int main(int argc, char** argv) {
    const std::string block = argc == 2 ? argv[1] : "";
    try {
        if (block == "ast") ast(); else if (block == "sem") sem(); else if (block == "runtime") runtime(); else return 2;
        std::cout << block << ": muestra correcta\n";
    } catch (const Diagnostic& d) {
        std::cerr << block << ": " << d.loc.line << ':' << d.loc.column << ": " << d.rule << ": " << d.what() << '\n'; return 1;
    } catch (const std::exception& e) { std::cerr << block << ": " << e.what() << '\n'; return 1; }
}
