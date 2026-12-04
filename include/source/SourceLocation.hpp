#pragma once

#include <memory>
#include <string>
#include <utility>

struct SourceLocation {
   SourceLocation() = default;

   SourceLocation(std::string filename, int line, int column)
      : line(line),
        column(column),
        filename_(std::make_shared<const std::string>(std::move(filename))) {}

   const std::string& filename() const {
      static const std::string empty;
      return filename_ ? *filename_ : empty;
   }

   int line = 1;
   int column = 1;

private:
   std::shared_ptr<const std::string> filename_;
};

inline bool operator==(const SourceLocation& lhs, const SourceLocation& rhs) {
   return lhs.line == rhs.line
       && lhs.column == rhs.column
       && lhs.filename() == rhs.filename();
}
