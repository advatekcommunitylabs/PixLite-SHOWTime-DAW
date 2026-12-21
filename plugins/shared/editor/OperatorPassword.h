#pragma once
#include <optional>
#include <string>

#if defined(_WIN32) || defined(__APPLE__)
std::optional<std::string> promptOperatorPassword(int locale);
#else
inline std::optional<std::string> promptOperatorPassword(int locale) { return {}; }
#endif
