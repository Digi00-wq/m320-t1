#pragma once

#include <absl/strings/string_view.h>
#include <optional>

std::optional<std::string> readFileContents(absl::string_view path);

// return false on error
bool writeFileContents(absl::string_view path, absl::string_view contents);
