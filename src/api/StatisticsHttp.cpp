#include "api/Controller.h"

#include <array>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#include <winhttp.h>
#else
#include <curl/curl.h>
#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#else
#include <openssl/sha.h>
#endif
#endif

namespace pixlite {
namespace {
constexpr std::size_t responseLimit = 64 * 1024;
constexpr int timeoutMs = 1500;

#ifdef _WIN32
struct WinHttpHandle {
  HINTERNET value;
  ~WinHttpHandle() { if (value) WinHttpCloseHandle(value); }
  operator HINTERNET() const { return value; }
};

void requireHttp(bool ok) {
  if (ok) return;
  if (GetLastError() == ERROR_WINHTTP_SECURE_FAILURE)
    throw ApiFailure{ControllerError::certificate};
  throw std::runtime_error("HTTP exchange failed");
}
#else
struct CurlResponse {
  std::string body;
  bool tooLarge = false;
};

std::size_t receive(char* bytes, std::size_t size, std::size_t count, void* context) {
  auto& response = *static_cast<CurlResponse*>(context);
  const auto length = size * count;
  if (length > responseLimit - response.body.size()) {
    response.tooLarge = true;
    return 0;
  }
  try { response.body.append(bytes, length); }
  catch (...) { return 0; }
  return length;
}
#endif
}

StatisticsHttpResponse statisticsHttp(const std::string& ip, bool secure,
    const std::string& target, const std::string& body) {
  if (!validIPv4(ip)) throw std::runtime_error("Invalid address");
#ifdef _WIN32
  WinHttpHandle session{WinHttpOpen(L"PixLite-SHOWTime-DAW/0.1",
      WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)};
  requireHttp(session.value != nullptr);
  requireHttp(WinHttpSetTimeouts(session, timeoutMs, timeoutMs, timeoutMs, timeoutMs) != FALSE);
  const std::wstring host(ip.begin(), ip.end()), path(target.begin(), target.end());
  WinHttpHandle connection{WinHttpConnect(session, host.c_str(), secure ? 4443 : 80, 0)};
  requireHttp(connection.value != nullptr);
  const bool post = !body.empty();
  WinHttpHandle request{WinHttpOpenRequest(connection, post ? L"POST" : L"GET",
      path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
      secure ? WINHTTP_FLAG_SECURE : 0)};
  requireHttp(request.value != nullptr);
  DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
  requireHttp(WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY,
      &redirectPolicy, sizeof(redirectPolicy)) != FALSE);
  DWORD disabled = WINHTTP_DISABLE_AUTHENTICATION | WINHTTP_DISABLE_COOKIES;
  requireHttp(WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &disabled, sizeof(disabled)) != FALSE);
  const auto length = static_cast<DWORD>(body.size());
  requireHttp(WinHttpSendRequest(request, post ? L"Content-Type: application/json\r\n" : nullptr,
      post ? DWORD(-1) : 0, post ? const_cast<char*>(body.data()) : nullptr, length, length, 0) != FALSE);
  requireHttp(WinHttpReceiveResponse(request, nullptr) != FALSE);
  DWORD code = 0, size = sizeof(code);
  requireHttp(WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
      WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX) != FALSE);
  StatisticsHttpResponse response{code, {}};
  if (code != 200) return response;
  const auto started = GetTickCount64();
  for (;;) {
    std::array<char, 4096> chunk{};
    DWORD received = 0;
    requireHttp(WinHttpReadData(request, chunk.data(), static_cast<DWORD>(chunk.size()), &received) != FALSE);
    if (received == 0) break;
    if (received > responseLimit - response.body.size())
      throw ApiFailure{ControllerError::tooLarge};
    if (GetTickCount64() - started >= timeoutMs) throw std::runtime_error("HTTP exchange timed out");
    response.body.append(chunk.data(), received);
  }
  return response;
#else
  static const auto initialized = curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK;
  if (!initialized) throw std::runtime_error("HTTP unavailable");
  auto* handle = curl_easy_init();
  if (!handle) throw std::runtime_error("HTTP unavailable");
  struct CurlHandle {
    CURL* value;
    curl_slist* header = nullptr;
    ~CurlHandle() { curl_easy_cleanup(value); curl_slist_free_all(header); }
  } request{handle};
  const auto url = (secure ? "https://" + ip + ":4443" : "http://" + ip) + target;
  CurlResponse response;
  curl_easy_setopt(handle, CURLOPT_URL, url.c_str());
  curl_easy_setopt(handle, CURLOPT_PROXY, "");
  curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);
  curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, static_cast<long>(timeoutMs));
  curl_easy_setopt(handle, CURLOPT_HTTP_VERSION, CURL_HTTP_VERSION_1_1);
  curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 0L);
  curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 2L);
  curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 1L);
  curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, receive);
  curl_easy_setopt(handle, CURLOPT_WRITEDATA, &response);
  if (!body.empty()) {
    request.header = curl_slist_append(nullptr, "Content-Type: application/json");
    if (!request.header) throw std::runtime_error("HTTP unavailable");
    curl_easy_setopt(handle, CURLOPT_HTTPHEADER, request.header);
    curl_easy_setopt(handle, CURLOPT_POSTFIELDS, body.c_str());
  }
  const auto result = curl_easy_perform(handle);
  if (response.tooLarge) throw ApiFailure{ControllerError::tooLarge};
  if (result == CURLE_PEER_FAILED_VERIFICATION)
    throw ApiFailure{ControllerError::certificate};
  if (result != CURLE_OK) throw std::runtime_error("HTTP exchange failed");
  long code = 0;
  curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &code);
  return {static_cast<unsigned>(code), std::move(response.body)};
#endif
}

std::string operatorPasswordHash(const std::string& password) {
  std::array<unsigned char, 32> digest{};
#ifdef _WIN32
  BCRYPT_ALG_HANDLE algorithm = nullptr;
  if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
    throw std::runtime_error("SHA-256 unavailable");
  const auto status = BCryptHash(algorithm, nullptr, 0,
      reinterpret_cast<PUCHAR>(const_cast<char*>(password.data())), static_cast<ULONG>(password.size()),
      digest.data(), static_cast<ULONG>(digest.size()));
  BCryptCloseAlgorithmProvider(algorithm, 0);
  if (status != 0) throw std::runtime_error("SHA-256 unavailable");
#elif defined(__APPLE__)
  CC_SHA256(password.data(), static_cast<CC_LONG>(password.size()), digest.data());
#else
  SHA256(reinterpret_cast<const unsigned char*>(password.data()), password.size(), digest.data());
#endif
  constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  std::string encoded;
  unsigned buffer = 0, bits = 0;
  for (auto byte : digest) {
    buffer = (buffer << 8) | byte;
    bits += 8;
    while (bits >= 6) {
      bits -= 6;
      encoded += alphabet[(buffer >> bits) & 63];
    }
  }
  if (bits) encoded += alphabet[(buffer << (6 - bits)) & 63];
  return encoded;
}

}
