// The type checker of Tiny, written as a Visitor (pattern B of the slides).
#pragma once
#include <string>
#include <unordered_map>
#include "Ast.hpp"
#include "Diagnostics.hpp"
#include <map>

namespace tiny {

class TypeChecker : public Visitor {
public:
    explicit TypeChecker(Diagnostics& diags) : diags_(diags) {}

    // Checks the whole program and reports every error to the Diagnostics.
    void checkProgram(const Program& program);

    void warnUnused(const std::map<std::string, int>& uses){
        for(const auto& [name, sym] : symbols_){
            if(uses.find(name) == uses.end()){
                diags_.warning(sym.declaredAt, "'" + name + "' is declared but never used");
            }

        }
    }

    // Expressions: each visit() stores the type of the node in result_.
    void visit(const IntLiteral& e) override;
    void visit(const BoolLiteral& e) override;
    void visit(const Ident& e) override;          // Step 2b
    void visit(const UnaryExpr& e) override;
    void visit(const BinaryExpr& e) override;
    void visit(const CondExpr& e) override;       // Step 3

    // Statements: they have no type, they are only "ok" or not.
    void visit(const VarDecl& s) override;        // Step 2b
    void visit(const Assign& s) override;         // Step 2c
    void visit(const Print& s) override;
    void visit(const If& s) override;
    void visit(const While& s) override;          // Step 4
    void visit(const Break& s) override;          // Step 4
    void visit(const Block& b) override;
    void visit(const Program& p) override;

private:
    // Visits e and returns its type (a synthesized attribute). Step 2a.
    Type check(const Expr& e);

    // Checks a condition of if/while/?:. Reports an error if its type is not
    // bool (and not Error). Returns true only when the type is bool.
    bool requireBool(const Expr& cond, const std::string& construct);

    // What the checker remembers about a variable: metadata, never a value.
    struct Symbol {
        Type type;                  // inferred from the initializer
        SourceLocation declaredAt;  // the location of the VarDecl
    };

    // Tiny has a single scope: every variable is global.
    std::unordered_map<std::string, Symbol> symbols_;

    // accept() returns void, so each visit(Expr) leaves its type here.
    Type result_ = Type::Error;

    // Inherited attribute for Step 4: how many loops enclose the current node.
    int loopDepth_ = 0;

    Diagnostics& diags_;
};

} // namespace tiny
