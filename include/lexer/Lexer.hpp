#pragma once

#include <optional>
#include <stdexcept>
#include <string>

#include "source/CharSource.hpp"
#include "lexer/Token.hpp"

class LexicalError : public std::runtime_error {
public:
   LexicalError(const std::string& message, std::string lexeme, SourceLocation location);

   const std::string& lexeme() const;
   const SourceLocation& location() const;

private:
   std::string lexeme_;
   SourceLocation location_;
};

class Lexer {
public:
   explicit Lexer(CharSource& source);

   Token nextToken();

private:
   CharSource& source_;
   SourceLocation location_;
   std::optional<char> current_;
   SourceLocation nextLocation_;
   std::optional<char> next_;

   char advance();
   bool match(char expected);
   bool skipWhitespace();
   bool skipComment();

   std::optional<Token> readSymbolOrOperator(char c, SourceLocation start);

   Token readStringLiteral(SourceLocation start);
   Token readCharLiteral(SourceLocation start);
   Token readNumberLiteral(char first, SourceLocation start);
   Token readIdentifierOrKeyword(char first, SourceLocation start);

};
