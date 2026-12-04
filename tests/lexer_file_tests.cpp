#include <gtest/gtest.h>
#include "TestsUtils.hpp"

#include "lexer/Token.hpp"
#include "source/CharSource.hpp"

#include <fstream>
#include <sstream>
#include <string>

TEST(FileSource, FileSourceSimpleDeclaration) {
   const std::string filename = "lexer_file_source_test.djm";

   {
      std::ofstream file(filename);
      file << "int x = 5\n";
   }

   const auto tokens = tokenizeFile(filename);

   assertToken(tokens[0], TokenType::KwInt, "int", 1, 1);
   assertToken(tokens[1], TokenType::Identifier, "x", 1, 5);
   assertToken(tokens[2], TokenType::Assign, "=", 1, 7);
   assertToken(tokens[3], TokenType::IntLiteral, "5", 1, 9);
   assertToken(tokens[4], TokenType::Newline, "\\n", 1, 10);
   assertToken(tokens[5], TokenType::EndOfFile, "", 2, 1);
}

static void testFileSourceWithFunction() {
   const std::string filename = "lexer_file_function_test.djm";

   {
      std::ofstream file(filename);
      file << "fun add(x: int, y: int) -> int {\n";
      file << "return x + y\n";
      file << "}\n";
   }

   const auto tokens = tokenizeFile(filename);

   assertToken(tokens[0], TokenType::KwFun, "fun", 1, 1);
   assertToken(tokens[1], TokenType::Identifier, "add", 1, 5);
   assertToken(tokens[2], TokenType::LParen, "(", 1, 8);
   assertToken(tokens[3], TokenType::Identifier, "x", 1, 9);
   assertToken(tokens[4], TokenType::Colon, ":", 1, 10);
   assertToken(tokens[5], TokenType::KwInt, "int", 1, 12);
   assertToken(tokens[6], TokenType::Comma, ",", 1, 15);
   assertToken(tokens[7], TokenType::Identifier, "y", 1, 17);
   assertToken(tokens[8], TokenType::Colon, ":", 1, 18);
   assertToken(tokens[9], TokenType::KwInt, "int", 1, 20);
   assertToken(tokens[10], TokenType::RParen, ")", 1, 23);
   assertToken(tokens[11], TokenType::Arrow, "->", 1, 25);
   assertToken(tokens[12], TokenType::KwInt, "int", 1, 28);
   assertToken(tokens[13], TokenType::LBrace, "{", 1, 32);
   assertToken(tokens[14], TokenType::Newline, "\\n", 1, 33);

   assertToken(tokens[15], TokenType::KwReturn, "return", 2, 1);
   assertToken(tokens[16], TokenType::Identifier, "x", 2, 8);
   assertToken(tokens[17], TokenType::Plus, "+", 2, 10);
   assertToken(tokens[18], TokenType::Identifier, "y", 2, 12);
   assertToken(tokens[19], TokenType::Newline, "\\n", 2, 13);

   assertToken(tokens[20], TokenType::RBrace, "}", 3, 1);
   assertToken(tokens[21], TokenType::Newline, "\\n", 3, 2);
   assertToken(tokens[22], TokenType::EndOfFile, "", 4, 1);
}


TEST(CharSource, TracksPositionWhileReading) {
   std::istringstream input("a\nb");
   CharSource source(input, "inline.djm");

   EXPECT_EQ(source.currentLocation(), (SourceLocation{"inline.djm", 1, 1}));
   EXPECT_EQ(source.read(), 'a');
   EXPECT_EQ(source.currentLocation(), (SourceLocation{"inline.djm", 1, 2}));
   EXPECT_EQ(source.read(), '\n');
   EXPECT_EQ(source.currentLocation(), (SourceLocation{"inline.djm", 2, 1}));
   EXPECT_EQ(source.read(), 'b');
   EXPECT_EQ(source.read(), std::nullopt);
   EXPECT_EQ(source.currentLocation(), (SourceLocation{"inline.djm", 2, 2}));
}

TEST(CharSource, DistinguishesNullByteFromEndOfInput) {
   std::istringstream input(std::string(1, '\0'));
   CharSource source(input, "null.djm");

   EXPECT_EQ(source.read(), '\0');
   EXPECT_EQ(source.read(), std::nullopt);
}

TEST(CharSource, EmptyInputStartsAtEnd) {
   std::istringstream input;
   CharSource source(input, "empty.djm");

   EXPECT_EQ(source.read(), std::nullopt);
   EXPECT_EQ(source.currentLocation(), (SourceLocation{"empty.djm", 1, 1}));
}

TEST(CharSource, TokensShareFilenameAfterInputIsDestroyed) {
   const auto tokens = tokenizeString("example.djm", "int x");
   ASSERT_GE(tokens.size(), 2u);

   const auto& first = tokens[0].location().filename();
   const auto& second = tokens[1].location().filename();
   EXPECT_EQ(first, "example.djm");
   EXPECT_EQ(&first, &second);
}

TEST(LexerIgnoredInput, PreservesNewlinesInsideParenthesesAndBrackets) {
   const auto tokens = tokenizeString(
      "comments.djm", "([ \t/* block */ // line\n\n  8/2])\n"
   );

   ASSERT_EQ(tokens.size(), 11u);
   assertToken(tokens[0], TokenType::LParen, "(", 1, 1);
   assertToken(tokens[1], TokenType::LBracket, "[", 1, 2);
   assertToken(tokens[2], TokenType::Newline, "\\n", 1, 24);
   assertToken(tokens[3], TokenType::Newline, "\\n", 2, 1);
   assertToken(tokens[4], TokenType::IntLiteral, "8", 3, 3);
   assertToken(tokens[5], TokenType::Divide, "/", 3, 4);
   assertToken(tokens[6], TokenType::IntLiteral, "2", 3, 5);
   assertToken(tokens[7], TokenType::RBracket, "]", 3, 6);
   assertToken(tokens[8], TokenType::RParen, ")", 3, 7);
   assertToken(tokens[9], TokenType::Newline, "\\n", 3, 8);
   assertToken(tokens[10], TokenType::EndOfFile, "", 4, 1);
}

TEST(LexerIgnoredInput, ReportsUnterminatedBlockCommentAtOpeningSlash) {
   assertLexicalError("comments.djm", "  /* open\n", "/*", 1, 3);
}
