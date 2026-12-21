#include "TestSupport.h"
#include "playback/CueEngine.h"

#include <chrono>
#include <string_view>

using namespace pixlite;
using namespace std::chrono_literals;

void adarTest() {
  const auto request = discoveryRequest();
  require(request[8] == 0x12 && request[12] == 'P' && request[26] == 0xff &&
          request[31] == 0xff && request[32] == 0 && request[33] == 0, "ADAR request fields");

  const std::string bytes = std::string("DiscProt\x21\x02\x01\x01") +
      R"({"prodFamily":1349089331,"oem":0,"hasWebIf":true,"inEmergRecovery":false,"macAddr":"01:23:45:67:89:ab","ipAddr":"192.168.0.10","prodName":"PixLite A4-S Mk3","nickname":"Stage","fwVer":"3.16.0"})";
  auto parse = [](const std::string& packet) {
    return parseDiscovery(reinterpret_cast<const std::uint8_t*>(packet.data()), packet.size());
  };
  const auto found = parse(bytes);
  require(found && found->name == "Stage" && found->mac == "0123456789AB", "ADAR valid response");
  require(!parse("DiscProt") && !parse(bytes.substr(0, bytes.size() - 1)), "Malformed ADAR accepted");
  std::string recovery = bytes;
  const auto flag = recovery.find("false");
  recovery.replace(flag, 5, "true");
  require(!parse(recovery), "Recovery controller accepted");
  require(!validIPv4("239.1.1.1") && !validIPv4("999.1.1.1") &&
          !validIPv4(std::string("1.2.3.4\0junk", 12)) && validIPv4("192.168.0.50"),
          "IPv4 validation");
}
