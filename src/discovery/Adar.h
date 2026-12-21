#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace pixlite {

struct Device {
  std::string mac;
  std::string ip;
  std::string name;
  std::string firmware;
  bool mock = false;

  std::string label() const;
};

bool validIPv4(const std::string& address);
std::string normaliseMac(const std::string& input);
std::array<std::uint8_t, 34> discoveryRequest();
std::optional<Device> parseDiscovery(const std::uint8_t* data, std::size_t size);
std::vector<Device> scanAdar(const std::atomic<bool>& cancelled);

}
