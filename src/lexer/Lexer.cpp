#include "lexer/Lexer.hpp"

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

#include "lexer/CharBasicLib.hpp"
#include "lexer/Token.hpp"

namespace {

int64_t parseIntLiteral(const std::string& text) {
   int64_t result = 0;
   for (char c : text) {
      if (!isDigit(c)) {
         throw std::invalid_argument("Niedozwolony znak w liczbie");
      }

      const int digit = c - '0';
      if (result > (INT64_MAX - digit) / 10) {
         throw std::out_of_range("Liczba wykracza poza zakres int64");
      }

      result = result * 10 + digit;
   }

   return result;
}

double parseFloatLiteral(const std::string& text) {
   double result = 0.0;
   size_t i = 0;

   while (i < text.size() && text[i] != '.') {
      result = result * 10.0 + (text[i] - '0');
      ++i;
   }

   if (i < text.size()) {
      ++i;
      double weight = 0.1;
      while (i < text.size()) {
         result += (text[i] - '0') * weight;
         weight /= 10.0;
         ++i;
      }
   }

   return result;
}

bool isValidSimpleEscape(char c) {
   return c == 'n' ||
          c == 't' ||
          c == 'r' ||
          c == '\\' ||
          c == '"' ||
          c == '\'';
}

char decodeSimpleEscape(char c) {
   switch (c) {
      case 'n': return '\n';
      case 't': return '\t';
      case 'r': return '\r';
      case '\\': return '\\';
      case '"': return '"';
      case '\'': return '\'';

      default:
         throw std::invalid_argument("invalid escape sequence");
   }
}

} // namespace

Lexer::Lexer(CharSource& source)
   : source_(source),
     location_(source_.currentLocation()),
     current_(source_.read()),
     nextLocation_(source_.currentLocation()),
     next_(current_ ? source_.read() : std::nullopt) {}

char Lexer::advance() {
   const char consumed = *current_;
   current_ = next_;
   location_ = nextLocation_;
   if (current_) {
      nextLocation_ = source_.currentLocation();
      next_ = source_.read();
   }
   return consumed;
}

bool Lexer::match(char expected) {
   if (current_ != expected) {
      return false;
   }
   advance();
   return true;
}

Token Lexer::nextToken() {
   std::optional<Token> error;
   while (skipWhitespace() || skipComment(error)) {
   }

   if (error) {
      return *error;
   }

   const SourceLocation start = location_;
   if (!current_) {
      return makeToken(TokenType::EndOfFile, "", start);
   }

   const char c = advance();
   if (c == '\n') {
      return makeToken(TokenType::Newline, "\\n", start);
   }

   if (auto token = readSymbolOrOperator(c, start)) {
      return *token;
   }

   if (c == '"') {
      return readStringLiteral(start);
   }

   if (c == '\'') {
      return readCharLiteral(start);
   }

   if (isDigit(c)) {
      return readNumberLiteral(c, start);
   }

   if (isAlpha(c)) {
      return readIdentifierOrKeyword(c, start);
   }

   return makeInvalidToken(std::string(1, c), start);
}

bool Lexer::skipWhitespace() {
   if (!current_) {
      return false;
   }

   const bool continuedLine = *current_ == '\n' && (parenDepth_ > 0 || bracketDepth_ > 0);
   if (!isWhiteSpace(*current_) && !continuedLine) {
      return false;
   }

   advance();
   return true;
}

bool Lexer::skipComment(std::optional<Token>& error) {
   if (current_ != '/') {
      return false;
   }

   if (next_ == '/') {
      while (current_ && current_ != '\n') {
         advance();
      }
      return true;
   }

   if (next_ != '*') {
      return false;
   }

   const SourceLocation start = location_;
   advance(); // /
   advance(); // *

   while (current_) {
      if (advance() == '*' && match('/')) {
         return true;
      }
   }

   error = makeInvalidToken("unterminated block comment", start);
   return true;
}

std::optional<Token> Lexer::readSymbolOrOperator(char c, SourceLocation start) {
   switch (c) {
      case '(':
         ++parenDepth_;
         return makeToken(TokenType::LParen, "(", start);

      case ')':
         if (parenDepth_ > 0) {
            --parenDepth_;
         }
         return makeToken(TokenType::RParen, ")", start);

      case '[':
         ++bracketDepth_;
         return makeToken(TokenType::LBracket, "[", start);

      case ']':
         if (bracketDepth_ > 0) {
            --bracketDepth_;
         }
         return makeToken(TokenType::RBracket, "]", start);

      case '{':
         return makeToken(TokenType::LBrace, "{", start);

      case '}':
         return makeToken(TokenType::RBrace, "}", start);

      case ',':
         return makeToken(TokenType::Comma, ",", start);

      case '.':
         return makeToken(TokenType::Dot, ".", start);

      case ':':
         return makeToken(TokenType::Colon, ":", start);

      case '?':
         return makeToken(TokenType::OpFilter, "?", start);

      case '+':
         return makeToken(TokenType::Plus, "+", start);

      case '*':
         return makeToken(TokenType::Multiply, "*", start);

      case '/':
         return makeToken(TokenType::Divide, "/", start);

      case '^':
         return makeToken(TokenType::Power, "^", start);

      case '-':
         if (match('>')) {
            return makeToken(TokenType::Arrow, "->", start);
         }

         return makeToken(TokenType::Minus, "-", start);

      case '!':
         if (match('=')) {
            return makeToken(TokenType::NotEqual, "!=", start);
         }

         return makeToken(TokenType::Not, "!", start);

      case '=':
         if (match('=')) {
            return makeToken(TokenType::Equal, "==", start);
         }

         return makeToken(TokenType::Assign, "=", start);

      case '<':
         if (match('=')) {
            return makeToken(TokenType::LessEqual, "<=", start);
         }

         return makeToken(TokenType::Less, "<", start);

      case '>':
         if (match('=')) {
            return makeToken(TokenType::GreaterEqual, ">=", start);
         }

         return makeToken(TokenType::Greater, ">", start);

      case '|':
         if (match('>')) {
            return makeToken(TokenType::OpMap, "|>", start);
         }

         return makeInvalidToken("|", start);

      default:
         return std::nullopt;
   }
}

Token Lexer::readStringLiteral(SourceLocation start) {
   std::string lexeme = "\"";
   std::string value;

   while (current_ && current_ != '"') {
      char c = *current_;

      if (c == '\n') {
         return makeInvalidToken(lexeme, start);
      }

      advance();
      lexeme.push_back(c);

      if (c == '\\') {
         if (!current_) {
            return makeInvalidToken(lexeme, start);
         }

         char escaped = advance();
         lexeme.push_back(escaped);

         if (!isValidSimpleEscape(escaped)) {
            return makeInvalidToken(lexeme, start);
         }

         value.push_back(decodeSimpleEscape(escaped));
      } else {
         value.push_back(c);
      }
   }

   if (!current_) {
      return makeInvalidToken(lexeme, start);
   }

   lexeme.push_back(advance()); // "

   return makeStringToken(lexeme, start, value);
}

Token Lexer::readCharLiteral(SourceLocation start) {
   std::string lexeme = "'";
   char value = '\0';

   if (!current_ || current_ == '\n') {
      return makeInvalidToken(lexeme, start);
   }

   char c = advance();
   lexeme.push_back(c);

   if (c == '\\') {
      if (!current_) {
         return makeInvalidToken(lexeme, start);
      }

      char escaped = advance();
      lexeme.push_back(escaped);

      if (!isValidSimpleEscape(escaped)) {
         return makeInvalidToken(lexeme, start);
      }

      value = decodeSimpleEscape(escaped);
   } else {
      if (c == '\'') {
         return makeInvalidToken(lexeme, start);
      }

      value = c;
   }

   if (!current_ || current_ != '\'') {
      return makeInvalidToken(lexeme, start);
   }

   lexeme.push_back(advance()); // '

   return makeCharToken(lexeme, start, value);
}

Token Lexer::readNumberLiteral(char first, SourceLocation start) {
   std::string lexeme(1, first);
   bool hasDot = false;

   while (current_) {
      if (isDigit(*current_)) {
         lexeme.push_back(advance());
      } else if (current_ == '.' && !hasDot && next_ && isDigit(*next_)) {
         lexeme.push_back(advance());
         hasDot = true;
      } else {
         break;
      }
   }

   if (current_ && isAlphaNumericOrUnderscore(*current_)) {
      while (current_ && (isAlphaNumericOrUnderscore(*current_) || current_ == '.')) {
         lexeme.push_back(advance());
      }
      return makeInvalidToken(lexeme, start);
   }

   try {
      if (hasDot) {
         return makeFloatToken(lexeme, start, parseFloatLiteral(lexeme));
      }
      return makeIntToken(lexeme, start, parseIntLiteral(lexeme));
   } catch (const std::exception&) {
      return makeInvalidToken(lexeme, start);
   }
}

Token Lexer::readIdentifierOrKeyword(char first, SourceLocation start) {
   std::string lexeme;
   lexeme.push_back(first);

   while (current_ && isAlphaNumericOrUnderscore(*current_)) {
      lexeme.push_back(advance());
   }

   TokenType type = keywordType(lexeme);

   if (type == TokenType::BoolLiteral) {
      return makeBoolToken(lexeme, start, lexeme == "true");
   }

   return makeToken(type, lexeme, start);
}
