#pragma once

#include <cstdlib>
#include <iostream>

inline void require(bool passed, const char* reason) {
  if (passed) return;
  std::cerr << reason << '\n';
  std::exit(EXIT_FAILURE);
}
