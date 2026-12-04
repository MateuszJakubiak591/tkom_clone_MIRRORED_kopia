#include "lexer/Lexer.hpp"

#include <cstdint>
#include <optional>
#include <regex>
#include <stdexcept>
#include <string>
#include <utility>

#include "lexer/CharBasicLib.hpp"
#include "lexer/Token.hpp"

namespace {

int64_t parseIntLiteral(const std::string& text) {
   int64_t result = 0;
   for (char c : text) {
      const int digit = c - '0';
      if (result > (INT64_MAX - digit) / 10) {
         throw std::out_of_range("Liczba wykracza poza zakres int64");
      }

      result = result * 10 + digit;
   }

   return result;
}

double parseFloatLiteral(const std::string& text, std::size_t decimalPoint) {
   double result = 0.0;
   for (std::size_t i = 0; i < decimalPoint; ++i) {
      result = result * 10.0 + (text[i] - '0');
   }

   double weight = 0.1;
   for (std::size_t i = decimalPoint + 1; i < text.size(); ++i) {
      result += (text[i] - '0') * weight;
      weight /= 10.0;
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

LexicalError::LexicalError(const std::string& message, std::string lexeme, SourceLocation location)
   : std::runtime_error(message),
     lexeme_(std::move(lexeme)),
     location_(std::move(location)) {}

const std::string& LexicalError::lexeme() const {
   return lexeme_;
}

const SourceLocation& LexicalError::location() const {
   return location_;
}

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
   while (skipWhitespace() || skipComment()) {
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

   throw LexicalError("Niedozwolony znak", std::string(1, c), start);
}

bool Lexer::skipWhitespace() {
   if (!current_ || !isWhiteSpace(*current_)) {
      return false;
   }

   advance();
   return true;
}

bool Lexer::skipComment() {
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

   throw LexicalError("Niedomknięty komentarz blokowy", "/*", start);
}

std::optional<Token> Lexer::readSymbolOrOperator(char c, SourceLocation start) {
   switch (c) {
      case '(':
         return makeToken(TokenType::LParen, "(", start);

      case ')':
         return makeToken(TokenType::RParen, ")", start);

      case '[':
         return makeToken(TokenType::LBracket, "[", start);

      case ']':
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

         throw LexicalError("Niedozwolony operator", "|", start);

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
         throw LexicalError("Niedomknięty literał tekstowy", lexeme, start);
      }

      advance();
      lexeme.push_back(c);

      if (c == '\\') {
         if (!current_) {
            throw LexicalError("Niedokończona sekwencja specjalna", lexeme, start);
         }

         char escaped = advance();
         lexeme.push_back(escaped);

         if (!isValidSimpleEscape(escaped)) {
            throw LexicalError("Niedozwolona sekwencja specjalna", lexeme, start);
         }

         value.push_back(decodeSimpleEscape(escaped));
      } else {
         value.push_back(c);
      }
   }

   if (!current_) {
      throw LexicalError("Niedomknięty literał tekstowy", lexeme, start);
   }

   lexeme.push_back(advance()); // "

   return makeStringToken(lexeme, start, value);
}

Token Lexer::readCharLiteral(SourceLocation start) {
   std::string lexeme = "'";
   char value = '\0';

   if (!current_ || current_ == '\n') {
      throw LexicalError("Niedomknięty literał znaku", lexeme, start);
   }

   char c = advance();
   lexeme.push_back(c);

   if (c == '\\') {
      if (!current_) {
         throw LexicalError("Niedokończona sekwencja specjalna", lexeme, start);
      }

      char escaped = advance();
      lexeme.push_back(escaped);

      if (!isValidSimpleEscape(escaped)) {
         throw LexicalError("Niedozwolona sekwencja specjalna", lexeme, start);
      }

      value = decodeSimpleEscape(escaped);
   } else {
      if (c == '\'') {
         throw LexicalError("Pusty literał znaku", lexeme, start);
      }

      value = c;
   }

   if (!current_ || current_ != '\'') {
      throw LexicalError("Oczekiwano apostrofu zamykającego literał znaku", lexeme, start);
   }

   lexeme.push_back(advance()); // '

   return makeCharToken(lexeme, start, value);
}

Token Lexer::readNumberLiteral(char first, SourceLocation start) {
   static const std::regex invalidCharacter("[^0-9.]");
   std::string lexeme(1, first);

   auto readPart = [&] {
      while (current_ && isAlphaNumericOrUnderscore(*current_)) {
         lexeme.push_back(advance());
      }
   };

   readPart();
   const std::size_t decimalPoint = lexeme.size();
   if (current_ == '.' && next_ && isDigit(*next_)) {
      lexeme.push_back(advance());
      readPart();
   }

   if (std::regex_search(lexeme, invalidCharacter)) {
      while (current_ && (current_ == '.' || isAlphaNumericOrUnderscore(*current_))) {
         lexeme.push_back(advance());
      }
      throw LexicalError("Niepoprawny literał liczbowy", lexeme, start);
   }

   if (decimalPoint < lexeme.size()) {
      const double value = parseFloatLiteral(lexeme, decimalPoint);
      return makeFloatToken(std::move(lexeme), start, value);
   }

   try {
      const int64_t value = parseIntLiteral(lexeme);
      return makeIntToken(std::move(lexeme), start, value);
   } catch (const std::out_of_range& error) {
      throw LexicalError(error.what(), lexeme, start);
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
