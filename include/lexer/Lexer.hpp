#pragma once

#include <optional>

#include "source/CharSource.hpp"
#include "lexer/Token.hpp"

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

   int parenDepth_ = 0;
   int bracketDepth_ = 0;

   char advance();
   bool match(char expected);
   bool skipWhitespace();
   bool skipComment(std::optional<Token>& error);

   std::optional<Token> readSymbolOrOperator(char c, SourceLocation start);

   Token readStringLiteral(SourceLocation start);
   Token readCharLiteral(SourceLocation start);
   Token readNumberLiteral(char first, SourceLocation start);
   Token readIdentifierOrKeyword(char first, SourceLocation start);

};
