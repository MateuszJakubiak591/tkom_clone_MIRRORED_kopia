#pragma once

#include <istream>
#include <optional>
#include <string>

#include "source/SourceLocation.hpp"

class CharSource {
public:
   // The input stream must outlive the source.
   CharSource(std::istream& input, std::string filename);

   CharSource(const CharSource&) = delete;
   CharSource& operator=(const CharSource&) = delete;

   std::optional<char> read();
   SourceLocation currentLocation() const;

private:
   std::istream& input_;
   SourceLocation location_;
};
