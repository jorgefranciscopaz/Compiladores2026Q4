#include "Lexer.hpp"
#include <cctype>
#include <unordered_map>

namespace tiny {

namespace {

bool isDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }
bool isLetter(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_'; }

const std::unordered_map<std::string, Tok> keywords = {
    {"var", Tok::Var},     {"print", Tok::Print}, {"if", Tok::If},       {"else", Tok::Else},
    {"while", Tok::While}, {"break", Tok::Break}, {"true", Tok::True},   {"false", Tok::False},
};

} // namespace

char Lexer::peek(std::size_t ahead) const {
    return pos_ + ahead < src_.size() ? src_[pos_ + ahead] : '\0';
}

char Lexer::get() {
    char c = src_[pos_++];
    if (c == '\n') {
        ++line_;
        column_ = 1;
    } else {
        ++column_;
    }
    return c;
}

Token Lexer::next() {
    // Skip blanks and // comments.
    for (;;) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            get();
        } else if (c == '/' && peek(1) == '/') {
            while (peek() != '\n' && peek() != '\0') get();
        } else {
            break;
        }
    }

    SourceLocation loc{line_, column_};
    char c = peek();
    if (c == '\0') return {Tok::Eof, "", loc};

    if (isDigit(c)) {
        std::string text;
        while (isDigit(peek())) text += get();
        return {Tok::Int, text, loc};
    }

    if (isLetter(c)) {
        std::string text;
        while (isLetter(peek()) || isDigit(peek())) text += get();
        auto it = keywords.find(text);
        return {it != keywords.end() ? it->second : Tok::Ident, text, loc};
    }

    get();
    switch (c) {
        case '+': return {Tok::Plus, "+", loc};
        case '-': return {Tok::Minus, "-", loc};
        case '*': return {Tok::Star, "*", loc};
        case '/': return {Tok::Slash, "/", loc};
        case '?': return {Tok::Question, "?", loc};
        case ':': return {Tok::Colon, ":", loc};
        case '(': return {Tok::LParen, "(", loc};
        case ')': return {Tok::RParen, ")", loc};
        case '{': return {Tok::LBrace, "{", loc};
        case '}': return {Tok::RBrace, "}", loc};
        case ';': return {Tok::Semicolon, ";", loc};
        case '<':
            if (peek() == '=') { get(); return {Tok::Le, "<=", loc}; }
            return {Tok::Lt, "<", loc};
        case '>':
            if (peek() == '=') { get(); return {Tok::Ge, ">=", loc}; }
            return {Tok::Gt, ">", loc};
        case '=':
            if (peek() == '=') { get(); return {Tok::EqEq, "==", loc}; }
            return {Tok::Assign, "=", loc};
        case '!':
            if (peek() == '=') { get(); return {Tok::NotEq, "!=", loc}; }
            return {Tok::Not, "!", loc};
        default:
            break;
    }
    throw SyntaxError(loc, std::string("unexpected character '") + c + "'");
}

} // namespace tiny
