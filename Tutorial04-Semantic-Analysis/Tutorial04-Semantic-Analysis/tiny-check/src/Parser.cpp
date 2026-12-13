#include "Parser.hpp"
#include <utility>
#include <vector>

namespace tiny {

Parser::Parser(Lexer& lexer) : lexer_(lexer), current_(lexer.next()) {}

Token Parser::advance() {
    Token token = current_;
    current_ = lexer_.next();
    return token;
}

Token Parser::expect(Tok kind, const std::string& what) {
    if (!at(kind)) fail(what);
    return advance();
}

void Parser::fail(const std::string& expected) const {
    std::string found = at(Tok::Eof) ? "end of file" : "'" + current_.text + "'";
    throw SyntaxError(current_.loc, "expected " + expected + ", found " + found);
}

std::unique_ptr<Program> Parser::parseProgram() {
    std::vector<StmtPtr> stmts;
    while (!at(Tok::Eof)) stmts.push_back(statement());
    return std::make_unique<Program>(std::move(stmts));
}

StmtPtr Parser::statement() {
    switch (current_.kind) {
        case Tok::Var: {
            advance();
            Token name = expect(Tok::Ident, "a variable name");
            expect(Tok::Assign, "'=' (a 'var' needs an initial value)");
            ExprPtr init = expression();
            expect(Tok::Semicolon, "';'");
            return std::make_unique<VarDecl>(name.loc, name.text, std::move(init));
        }
        case Tok::Ident: {
            Token name = advance();
            expect(Tok::Assign, "'='");
            ExprPtr value = expression();
            expect(Tok::Semicolon, "';'");
            return std::make_unique<Assign>(name.loc, name.text, std::move(value));
        }
        case Tok::Print: {
            Token keyword = advance();
            ExprPtr value = expression();
            expect(Tok::Semicolon, "';'");
            return std::make_unique<Print>(keyword.loc, std::move(value));
        }
        case Tok::If: {
            Token keyword = advance();
            expect(Tok::LParen, "'('");
            ExprPtr cond = expression();
            expect(Tok::RParen, "')'");
            std::unique_ptr<Block> thenBlock = block();
            std::unique_ptr<Block> elseBlock;
            if (at(Tok::Else)) {
                advance();
                elseBlock = block();
            }
            return std::make_unique<If>(keyword.loc, std::move(cond), std::move(thenBlock),
                                        std::move(elseBlock));
        }
        case Tok::While: {
            Token keyword = advance();
            expect(Tok::LParen, "'('");
            ExprPtr cond = expression();
            expect(Tok::RParen, "')'");
            std::unique_ptr<Block> body = block();
            return std::make_unique<While>(keyword.loc, std::move(cond), std::move(body));
        }
        case Tok::Break: {
            Token keyword = advance();
            expect(Tok::Semicolon, "';'");
            return std::make_unique<Break>(keyword.loc);
        }
        case Tok::LBrace:
            return block();
        default:
            fail("a statement");
    }
}

std::unique_ptr<Block> Parser::block() {
    Token open = expect(Tok::LBrace, "'{'");
    std::vector<StmtPtr> stmts;
    while (!at(Tok::RBrace)) {
        if (at(Tok::Eof)) fail("'}'");
        stmts.push_back(statement());
    }
    advance();
    return std::make_unique<Block>(open.loc, std::move(stmts));
}

ExprPtr Parser::expression() {
    ExprPtr cond = equality();
    if (!at(Tok::Question)) return cond;
    advance();
    ExprPtr thenExpr = expression();
    expect(Tok::Colon, "':'");
    ExprPtr elseExpr = expression();          // right associative: a ? b : c ? d : e
    SourceLocation loc = cond->loc();
    return std::make_unique<CondExpr>(loc, std::move(cond), std::move(thenExpr), std::move(elseExpr));
}

ExprPtr Parser::equality() {
    ExprPtr left = relational();
    while (at(Tok::EqEq) || at(Tok::NotEq)) {
        BinaryOp op = advance().kind == Tok::EqEq ? BinaryOp::Eq : BinaryOp::Ne;
        ExprPtr right = relational();
        SourceLocation loc = left->loc();
        left = std::make_unique<BinaryExpr>(loc, op, std::move(left), std::move(right));
    }
    return left;
}

ExprPtr Parser::relational() {
    ExprPtr left = additive();
    while (at(Tok::Lt) || at(Tok::Le) || at(Tok::Gt) || at(Tok::Ge)) {
        BinaryOp op = BinaryOp::Lt;
        switch (advance().kind) {
            case Tok::Le: op = BinaryOp::Le; break;
            case Tok::Gt: op = BinaryOp::Gt; break;
            case Tok::Ge: op = BinaryOp::Ge; break;
            default: break;
        }
        ExprPtr right = additive();
        SourceLocation loc = left->loc();
        left = std::make_unique<BinaryExpr>(loc, op, std::move(left), std::move(right));
    }
    return left;
}

ExprPtr Parser::additive() {
    ExprPtr left = term();
    while (at(Tok::Plus) || at(Tok::Minus)) {
        BinaryOp op = advance().kind == Tok::Plus ? BinaryOp::Add : BinaryOp::Sub;
        ExprPtr right = term();
        SourceLocation loc = left->loc();
        left = std::make_unique<BinaryExpr>(loc, op, std::move(left), std::move(right));
    }
    return left;
}

ExprPtr Parser::term() {
    ExprPtr left = unary();
    while (at(Tok::Star) || at(Tok::Slash)) {
        BinaryOp op = advance().kind == Tok::Star ? BinaryOp::Mul : BinaryOp::Div;
        ExprPtr right = unary();
        SourceLocation loc = left->loc();
        left = std::make_unique<BinaryExpr>(loc, op, std::move(left), std::move(right));
    }
    return left;
}

ExprPtr Parser::unary() {
    if (at(Tok::Minus) || at(Tok::Not)) {
        Token op = advance();
        ExprPtr operand = unary();
        return std::make_unique<UnaryExpr>(op.loc, op.kind == Tok::Minus ? UnaryOp::Neg : UnaryOp::Not,
                                           std::move(operand));
    }
    return primary();
}

ExprPtr Parser::primary() {
    switch (current_.kind) {
        case Tok::Int: {
            Token token = advance();
            if (token.text.size() > 10 || std::stoll(token.text) > 2147483647LL)
                throw SyntaxError(token.loc, "integer literal '" + token.text + "' is too large");
            return std::make_unique<IntLiteral>(token.loc, static_cast<int>(std::stoll(token.text)));
        }
        case Tok::True:
            return std::make_unique<BoolLiteral>(advance().loc, true);
        case Tok::False:
            return std::make_unique<BoolLiteral>(advance().loc, false);
        case Tok::Ident: {
            Token name = advance();
            return std::make_unique<Ident>(name.loc, name.text);
        }
        case Tok::LParen: {
            advance();
            ExprPtr inner = expression();          // no node for the parentheses
            expect(Tok::RParen, "')'");
            return inner;
        }
        default:
            fail("an expression");
    }
}

} // namespace tiny
