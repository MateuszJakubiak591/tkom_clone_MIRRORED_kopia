#include "TestsUtils.hpp"

#include "lexer/Lexer.hpp"
#include "source/CharSource.hpp"

#include <gtest/gtest.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

void runTest(const std::string& name, void (*testFunction)()) {
   std::cout << "[ RUN      ] " << name << "\n";
   testFunction();
   std::cout << "[       OK ] " << name << "\n";
}

static std::vector<Token> tokenize(std::istream& input, const std::string& filename) {
   CharSource source(input, filename);
   Lexer lexer(source);

   std::vector<Token> tokens;

   while (true) {
      Token token = lexer.nextToken();
      tokens.push_back(token);

      if (token.type() == TokenType::EndOfFile) {
         break;
      }
   }

   return tokens;
}

std::vector<Token> tokenizeString(const std::string& filename, const std::string& code) {
   std::istringstream input(code);
   return tokenize(input, filename);
}

std::vector<Token> tokenizeFile(const std::string& filename) {
   std::ifstream input(filename, std::ios::binary);
   if (!input) {
      throw std::runtime_error("Nie można otworzyć pliku: " + filename);
   }
   return tokenize(input, filename);
}

void assertToken(
   const Token& token,
   TokenType expectedType,
   const std::string& expectedLexeme,
   int expectedLine,
   int expectedColumn
) {
   if (token.type() != expectedType ||
       token.lexeme() != expectedLexeme ||
       token.location().line != expectedLine ||
       token.location().column != expectedColumn) {

      std::cerr << "Expected: "
                << tokenTypeToString(expectedType)
                << " \"" << expectedLexeme << "\" at "
                << expectedLine << ":" << expectedColumn << "\n";

      std::cerr << "Actual:   "
                << tokenTypeToString(token.type())
                << " \"" << token.lexeme() << "\" at "
                << token.location().line << ":"
                << token.location().column << "\n";
   }

   EXPECT_EQ(token.type(), expectedType);
   EXPECT_EQ(token.lexeme(), expectedLexeme);
   EXPECT_EQ(token.location().line, expectedLine);
   EXPECT_EQ(token.location().column, expectedColumn);
}

void assertToken(
   const Token& token,
   TokenType expectedType,
   const std::string& expectedLexeme,
   const TokenValue& expectedValue
) {
   EXPECT_EQ(token.type(), expectedType);
   EXPECT_EQ(token.lexeme(), expectedLexeme);
   

   EXPECT_EQ(token.value(), expectedValue);
}

void assertLexicalError(
   const std::string& filename,
   const std::string& code,
   const std::string& lexeme,
   int line,
   int column
) {
   try {
      tokenizeString(filename, code);
      FAIL() << "Expected a lexical error for " << code;
   } catch (const LexicalError& error) {
      EXPECT_EQ(error.lexeme(), lexeme);
      EXPECT_EQ(error.location(), (SourceLocation{filename, line, column}));
   }
}

void assertNoInvalidTokens(const std::vector<Token>& tokens) {
   for (const Token& token : tokens) {
      if (token.type() == TokenType::Invalid) {
         std::cerr << "Unexpected invalid token: "
                   << "\"" << token.lexeme() << "\" at "
                   << token.location().line << ":"
                   << token.location().column << "\n";
      }

      assert(token.type() != TokenType::Invalid);
   }
}