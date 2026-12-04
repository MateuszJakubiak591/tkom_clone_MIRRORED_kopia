#include "lexer/Lexer.hpp"
#include "lexer/Token.hpp"
#include "source/CharSource.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char** argv) {
   if (argc < 2) {
      std::cerr << "Użycie: " << argv[0] << " <plik.djm>\n";
      return 1;
   }

   const std::string path = argv[1];

   try {
      std::ifstream input(path, std::ios::binary);
      if (!input) {
         throw std::runtime_error("Nie można otworzyć pliku: " + path);
      }

      CharSource source(input, path);
      Lexer lexer(source);

      int i = 0;

      while (true) {
         Token token = lexer.nextToken();

         std::cout
            << "assertToken(tokens["
            << std::to_string(i)
            << "], TokenType::"
            << tokenTypeToString(token.type());

         if(token.type() == TokenType::StringLiteral){
            std::string s = token.lexeme();
            s.pop_back();
            std::cout << ", \"\\" << s << "\\\"\"";   "\\n";
         } else if(token.type() == TokenType::Newline){
            std::cout << ", \"\\\\n\"";
         }
         else {
            std::cout << ", \"" << token.lexeme() << "\"";
         }

         std::cout
            << ", " << token.location().line
            << ", " << token.location().column
            << ");\n";

         if (token.type() == TokenType::Newline) {
            std::cout << "\n";
         }

         if (token.type() == TokenType::EndOfFile) {
            break;
         }

         i++;
      }
   } catch (const LexicalError& error) {
      const auto& location = error.location();
      std::cerr << location.filename() << ':' << location.line << ':' << location.column
                << ": " << error.what() << " (" << error.lexeme() << ")\n";
      return 1;
   } catch (const std::exception& e) {
      std::cerr << "Błąd: " << e.what() << "\n";
      return 1;
   }

   return 0;
}