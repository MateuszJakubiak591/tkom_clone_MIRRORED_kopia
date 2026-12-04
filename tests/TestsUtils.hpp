#pragma once

#include "lexer/Token.hpp"

#include <string>
#include <vector>
#include <typeinfo>


std::vector<Token> tokenizeString(
   const std::string& filename,
   const std::string& code
);

std::vector<Token> tokenizeFile(const std::string& filename);

void assertToken(
   const Token& token,
   TokenType expectedType,
   const std::string& expectedLexeme,
   int expectedLine,
   int expectedColumn
);

void assertToken(
   const Token& token,
   TokenType expectedType,
   const std::string& expectedLexeme,
   const TokenValue& expectedValue = std::monostate{} // Domyślnie brak wartości
);

void assertLexicalError(
   const std::string& filename,
   const std::string& code,
   const std::string& lexeme,
   int line,
   int column
);

void assertNoInvalidTokens(const std::vector<Token>& tokens);