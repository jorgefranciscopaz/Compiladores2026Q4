#include <fstream>
#include <iostream>
#include <string>
#include "Lexer.hpp"
#include "Parser.hpp"
#include "LL1.hpp"
#include "Visitor.hpp"

// Forma de imprimir el AST (cada una funciona por separado)
enum class PrintMode
{
    Visitor, // --visitor : patron VISITOR (AstPrinter / printAST en Visitor.cpp)
    Dump     // --dump    : patron METODOS VIRTUALES (Node::dump en Dump.cpp)
};

// Parses one file. Returns true if it is syntactically valid.
// useLL1 = true  -> parser LL(1) por tabla (sin recursion)
// useLL1 = false -> parser recursivo descendente
static bool parseFile(const char *path, bool useLL1, PrintMode mode)
{
    std::ifstream in(path);

    if (!in.is_open()) {
        std::cerr << path << ": cannot open file\n";
        return false;
    }

    Lexer lexer(in);

    try {
        if (useLL1) {
            LL1Parser parser(lexer);
            parser.parse();
            std::cout << path << ": Parser sin recursion = Acepta\n";
        } else {
            Parser parser(lexer);
            ProgramPtr ast = parser.parse();
            std::cout << path << ": OK\n";

            if (mode == PrintMode::Visitor) {
                // Patron VISITOR: los nodos solo guardan datos;
                // la impresion vive en AstPrinter (printAST lo usa por dentro)
                std::cout << "\n== AST (Visitor) ==\n";
                printAST(*ast, std::cout);

                // Otro visitor sobre el mismo arbol, ahora devolviendo un valor (R = int)
                NodeCounter counter;
                std::cout << "\nTotal de nodos: " << counter.visit(*ast) << "\n";
            } else {
                // Patron METODOS VIRTUALES: cada nodo sabe imprimirse a si mismo
                std::cout << "\n== AST (dump) ==\n";
                ast->dump(std::cout);
            }
        }
    } catch (const ParseError& e) {
        std::cerr << path << ':' << e.line << ':' << e.column << ": error: " << e.what() << '\n';
        return false;
    }

    return true;
}

int main(int argc, const char *argv[]) {
    bool useLL1 = false;
    PrintMode mode = PrintMode::Visitor;
    int files = 0;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--ll1") useLL1 = true;
        else if (a == "--visitor") mode = PrintMode::Visitor;
        else if (a == "--dump") mode = PrintMode::Dump;
        else ++files;
    }

    if (files == 0) {
        std::cerr << "Usage: " << argv[0] << " [--ll1] [--visitor | --dump] <file path>...\n";
        return 1;
    }

    bool allOk = true;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--ll1" || a == "--visitor" || a == "--dump") continue;
        allOk = parseFile(argv[i], useLL1, mode) && allOk;
    }

    return allOk ? 0 : 2;
}
