#include "discovery/Adar.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include <nlohmann/json.hpp>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <stdexcept>

namespace pixlite {
namespace {

#ifdef _WIN32
using Socket = SOCKET;
constexpr Socket invalidSocket = INVALID_SOCKET;
#else
using Socket = int;
constexpr Socket invalidSocket = -1;
#endif

struct DiscoverySocket {
  Socket fd = invalidSocket;
#ifdef _WIN32
  WSADATA ws{};
  bool started = WSAStartup(MAKEWORD(2, 2), &ws) == 0;
#endif
  ~DiscoverySocket() {
#ifdef _WIN32
    if (fd != invalidSocket) closesocket(fd);
    if (started) WSACleanup();
#else
    if (fd != invalidSocket) close(fd);
#endif
  }
};

sockaddr_in address(const char* ip, unsigned short port) {
  sockaddr_in result{};
  result.sin_family = AF_INET;
  result.sin_port = htons(port);
  inet_pton(AF_INET, ip, &result.sin_addr);
  return result;
}

}

std::string normaliseMac(const std::string& input) {
  std::string result;
  for (const auto ch : input) {
    if (ch == ':' || ch == '-') continue;
    if (ch >= 'a' && ch <= 'f') result += static_cast<char>(ch - 'a' + 'A');
    else if ((ch >= 'A' && ch <= 'F') || (ch >= '0' && ch <= '9')) result += ch;
    else return {};
  }
  return result.size() == 12 && result != "000000000000" && result != "FFFFFFFFFFFF"
      ? result : std::string{};
}

std::string Device::label() const {
  if (mock) return name + " (mock)";
  return name.empty() ? ip : name + " (" + ip + ")";
}

bool validIPv4(const std::string& ip) {
  in_addr parsed{};
  if (ip.find('\0') != std::string::npos ||
      inet_pton(AF_INET, ip.c_str(), &parsed) != 1) return false;
  const auto first = ntohl(parsed.s_addr) >> 24;
  return first != 0 && first < 224;
}

std::array<std::uint8_t, 34> discoveryRequest() {
  std::array<std::uint8_t, 34> packet{};
  constexpr std::uint8_t prefix[] = {
      'D', 'i', 's', 'c', 'P', 'r', 'o', 't', 0x12, 0x01, 0x01, 0x01, 'P', 'i', 'x', '3'};
  std::copy(std::begin(prefix), std::end(prefix), packet.begin());
  std::fill(packet.begin() + 26, packet.begin() + 32, 0xff);
  return packet;
}

std::optional<Device> parseDiscovery(const std::uint8_t* data, std::size_t size) {
  constexpr std::uint8_t header[] = {
      'D', 'i', 's', 'c', 'P', 'r', 'o', 't', 0x21, 0x02, 0x01, 0x01};
  if (size <= sizeof(header) || size > 8192 ||
      std::memcmp(data, header, sizeof(header)) != 0) return {};
  try {
    const auto fields = nlohmann::json::parse(data + sizeof(header), data + size);
    if (fields.at("prodFamily") != 0x50697833 || fields.at("oem") != 0 ||
        fields.at("hasWebIf") != true || fields.at("inEmergRecovery") != false) return {};
    auto mac = normaliseMac(fields.at("macAddr").get<std::string>());
    auto ip = fields.at("ipAddr").get<std::string>();
    if (mac.empty() || !validIPv4(ip)) return {};
    auto name = fields.value("nickname", std::string{});
    if (name.empty()) name = fields.at("prodName").get<std::string>();
    return Device{mac, ip, name.substr(0, 63), fields.value("fwVer", std::string{}).substr(0, 63)};
  } catch (const nlohmann::json::exception&) {
    return {};
  }
}

std::vector<Device> scanAdar(const std::atomic<bool>& cancelled) {
  using namespace std::chrono;
  DiscoverySocket socket;
#ifdef _WIN32
  if (!socket.started) throw std::runtime_error("ADAR sockets unavailable");
#endif
  socket.fd = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (socket.fd == invalidSocket) throw std::runtime_error("ADAR socket unavailable");
  auto local = address("0.0.0.0", 0);
  if (bind(socket.fd, reinterpret_cast<const sockaddr*>(&local), sizeof(local)) != 0)
    throw std::runtime_error("ADAR socket bind failed");

  auto option = [&](int level, int key, const auto& value) {
    return setsockopt(socket.fd, level, key, reinterpret_cast<const char*>(&value), sizeof(value));
  };
  ip_mreq membership{};
  membership.imr_multiaddr = address("239.255.251.2", 0).sin_addr;
  membership.imr_interface = local.sin_addr;
  const bool multicast = option(IPPROTO_IP, IP_ADD_MEMBERSHIP, membership) == 0;
#ifdef _WIN32
  const int ttl = 255;
#else
  const unsigned char ttl = 255;
#endif
  option(IPPROTO_IP, IP_MULTICAST_TTL, ttl);
  const bool broadcast = option(SOL_SOCKET, SO_BROADCAST, 1) == 0;
  const auto packet = discoveryRequest();
  std::vector<Device> devices;
  bool sent = false;

  const std::array routes{std::pair{"239.255.251.1", multicast},
                          std::pair{"255.255.255.255", broadcast}};
  for (const auto& [ip, available] : routes) {
    if (cancelled.load()) return devices;
    if (!available || devices.size() >= 50) continue;
    const auto target = address(ip, 49151);
    if (sendto(socket.fd, reinterpret_cast<const char*>(packet.data()),
               static_cast<int>(packet.size()), 0,
               reinterpret_cast<const sockaddr*>(&target), sizeof(target)) < 0) continue;
    sent = true;
    const auto deadline = steady_clock::now() + milliseconds(550);
    while (steady_clock::now() < deadline && devices.size() < 50) {
      if (cancelled.load()) return devices;
      timeval timeout{0, 30000};
      fd_set pending;
      FD_ZERO(&pending);
      FD_SET(socket.fd, &pending);
#ifdef _WIN32
      const int descriptorCount = 0;
#else
      const int descriptorCount = socket.fd + 1;
#endif
      const auto ready = select(descriptorCount, &pending, nullptr, nullptr, &timeout);
      if (ready < 0) break;
      if (ready == 0) continue;
      std::array<std::uint8_t, 8193> response{};
      const auto size = recv(socket.fd, reinterpret_cast<char*>(response.data()),
                             static_cast<int>(response.size()), 0);
      if (size <= 0) continue;
      auto device = parseDiscovery(response.data(), static_cast<std::size_t>(size));
      if (!device) continue;
      const auto existing = std::find_if(devices.begin(), devices.end(), [&](const Device& item) {
        return item.mac == device->mac;
      });
      if (existing == devices.end()) devices.push_back(std::move(*device));
    }
  }
  if (!sent) throw std::runtime_error("ADAR discovery could not send");
  return devices;
}

}
