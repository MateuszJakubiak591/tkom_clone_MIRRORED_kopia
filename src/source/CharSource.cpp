#include "source/CharSource.hpp"

#include <utility>

CharSource::CharSource(std::istream& input, std::string filename)
   : input_(input),
     location_(std::move(filename), 1, 1) {}

std::optional<char> CharSource::read() {
   using Traits = std::istream::traits_type;

   const auto byte = input_.get();
   if (Traits::eq_int_type(byte, Traits::eof())) {
      return std::nullopt;
   }

   const char character = Traits::to_char_type(byte);
   if (character == '\n') {
      ++location_.line;
      location_.column = 1;
   } else {
      ++location_.column;
   }

   return character;
}

SourceLocation CharSource::currentLocation() const {
   return location_;
}
