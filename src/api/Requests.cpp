#include "Requests.h"
#include <algorithm>

namespace pixlite::api {

Json result(StatisticsHttpResponse response, const char* request, unsigned id,
            bool ackOnly) {
  if (response.status == 401 || response.status == 403)
    throw ApiFailure{ControllerError::denied, true};
  if (response.status != 200) throw ApiFailure{ControllerError::httpError};
  const auto body = Json::parse(response.body);
  if (body.at("resp") != request || (id && body.at("id") != id))
    throw ApiFailure{ControllerError::invalidResponse};
  if (body.contains("err")) {
    const auto code = body.at("err").at("code").get<int>();
    if (code == 10) throw ApiFailure{ControllerError::denied, false, code};
    throw ApiFailure{ControllerError::rejected, false, code};
  }
  if (ackOnly && !body.contains("result")) return Json::object();
  const auto& payload = body.at("result");
  if (!payload.is_object()) throw ApiFailure{ControllerError::invalidResponse};
  return payload;
}

Json post(const PhysicalSession& session, const StatisticsExchange& exchange,
          const char* request, unsigned id, const Json& params, bool ackOnly) {
  const Json body = {{"req", request}, {"id", id}, {"params", params}};
  return result(exchange(session.ip, session.secure, session.target, body.dump()), request, id, ackOnly);
}

std::string verifyIdentity(const PhysicalSession& session, const StatisticsExchange& exchange) {
  const auto identity = post(session, exchange, "constantRead", 1, {{"path", {"dev.macAddr"}}});
  auto mac = normaliseMac(identity.at("constant").at("dev").at("macAddr").get<std::string>());
  if (mac.empty() || (!session.mac.empty() && mac != normaliseMac(session.mac)))
    throw ApiFailure{ControllerError::identity};
  return mac;
}

bool cueFilename(const std::string& file) {
  if (file.size() > 63 || file.find_first_of("/\\:*?") != std::string::npos ||
      std::any_of(file.begin(), file.end(), [](unsigned char c) { return c < 32 || c == 127; }))
    return false;
  const auto dot = file.rfind('.');
  return dot != std::string::npos && dot > 0 &&
         (file.substr(dot) == ".scn" || file.substr(dot) == ".pl");
}

} // namespace pixlite::api
