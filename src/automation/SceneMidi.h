#pragma once

#include <array>
#include <cstdint>

namespace pixlite {
// Format 0, 96 ticks per quarter, one bar. Only the note onset recalls a file.
inline std::array<std::uint8_t, 35> sceneMidi(unsigned note) {
  const auto pitch = static_cast<std::uint8_t>(note);
  return {'M','T','h','d',0,0,0,6,0,0,0,1,0,96,
          'M','T','r','k',0,0,0,13,
          0,0x90,pitch,100, 24,0x80,pitch,0, 0x82,0x68,0xff,0x2f,0};
}
} // namespace pixlite
