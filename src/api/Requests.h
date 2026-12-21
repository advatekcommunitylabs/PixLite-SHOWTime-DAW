#pragma once

#include "api/Controller.h"
#include <nlohmann/json.hpp>

namespace pixlite::api {
// Firmware 4.0.0 reads progInt sequentially. Keep op before fc on the wire.
using Json = nlohmann::ordered_json;

Json result(StatisticsHttpResponse response, const char* request, unsigned id = 0,
            bool ackOnly = false);
Json post(const PhysicalSession& session, const StatisticsExchange& exchange,
          const char* request, unsigned id, const Json& params, bool ackOnly = false);
std::string verifyIdentity(const PhysicalSession& session, const StatisticsExchange& exchange);
bool cueFilename(const std::string& file);

} // namespace pixlite::api
