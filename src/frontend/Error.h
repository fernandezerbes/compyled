#pragma once

#include "Types.h"
#include <stdexcept>
#include <string>

namespace compyled::error {

class CompyledException : public std::runtime_error {
public:
  CompyledException(std::string &&Message, types::SourceLocation Location);
  ~CompyledException() override = default;

private:
  types::SourceLocation Location_;
};

} // namespace compyled::error