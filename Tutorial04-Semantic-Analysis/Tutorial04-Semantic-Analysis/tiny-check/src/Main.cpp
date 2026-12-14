// Driver of tiny-check.
//
//   tiny-check FILE           check FILE; print "no errors" or every error
//   tiny-check --ast FILE     print the AST (no checking)
//   tiny-check --uses FILE    print how many times each variable is read (Step 1)
//   tiny-check --types FILE   check FILE, then print the AST with the type of
//                             every expression (the decorations, Step 2a)
//
// Exit codes: 0 no errors, 1 syntax error, 2 semantic errors,
//             4 an unfinished TODO was reached, 64 bad command line or file.
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "Diagnostics.hpp"
#include "Lexer.hpp"
#include "Parser.hpp"
#include "Todo.hpp"
#include "TypeChecker.hpp"
#include "UseCounter.hpp"

using namespace tiny;

namespace {

int usage() {
    std::cerr << "usage: tiny-check [--ast | --uses | --types] FILE\n";
    return 64;
}

} // namespace

int main(int argc, char** argv) {
    std::string mode = "check";
    std::string path;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--ast" || arg == "--uses" || arg == "--types") mode = arg.substr(2);
        else if (!arg.empty() && arg[0] == '-') return usage();
        else if (path.empty()) path = arg;
        else return usage();
    }
    if (path.empty()) return usage();

    std::ifstream file(path);
    if (!file) {
        std::cerr << "tiny-check: cannot open '" << path << "'\n";
        return 64;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();

    try {
        Lexer lexer(buffer.str());
        Parser parser(lexer);
        std::unique_ptr<Program> program = parser.parseProgram();

        if (mode == "ast") {
            program->dump(std::cout, 0, false);
            return 0;
        }
        if (mode == "uses") {
            for (const auto& [name, count] : countUses(*program))
                std::cout << name << ": " << count << '\n';
            return 0;
        }

        Diagnostics diags;
        TypeChecker checker(diags);
        checker.checkProgram(*program);
        checker.warnUnused(countUses(*program));
        diags.print(std::cerr, path);

        if (mode == "types") program->dump(std::cout, 0, true);
        else if (diags.empty()) std::cout << "no errors\n";
        return diags.empty() ? 0 : 2;
    } catch (const SyntaxError& e) {
        std::cerr << path << ':' << e.loc.line << ':' << e.loc.column << ": syntax error: " << e.what() << '\n';
        return 1;
    } catch (const TodoError& e) {
        std::cerr << "TODO: " << e.what() << '\n';
        return 4;
    }
}
