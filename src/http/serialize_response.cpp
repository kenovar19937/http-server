#include "serialize_response.h"

#include <stdexcept>
#include <string>
#include <string_view>

namespace http {
namespace {

[[nodiscard]] std::string_view VersionToString(Version version) {
  switch (version) {
    case Version::k1_0:
      return "1.0";
    case Version::k1_1:
      return "1.1";
    case Version::kUnknown:
      return "Unknown";
  }
  throw std::runtime_error("Unknown Version");
}

[[nodiscard]] std::string_view StatusToString(StatusCode status_code) {
  switch (status_code) {
    case StatusCode::kOk:
      return "OK";
    case StatusCode::kCreated:
      return "Created";
    case StatusCode::kBadRequest:
      return "Bad Request";
    case StatusCode::kNotFound:
      return "Not Found";
    case StatusCode::kContentTooLarge:
      return "Content Too Large";
    case StatusCode::kUriTooLong:
      return "URI Too Long";
    case StatusCode::kInternalServerError:
      return "Internal Server Error";
    case StatusCode::kNotImplemented:
      return "Not Implemented";
    case StatusCode::kServiceUnavailable:
      return "Service Unavailable";
    case StatusCode::kHttpVersionNotSupported:
      return "HTTP Version Not Supported";
    case StatusCode::kRequestHeaderFieldsTooLarge:
      return "Request Header Fields Too Large";
    case StatusCode::kUnknown:
      return "Unknown";
  }

  throw std::runtime_error("Unknown StatusCode");
}

}  // namespace

[[nodiscard]] std::string SerializeResponse(const Response& response) {
  std::string serialized_response{"HTTP/"};
  serialized_response += VersionToString(response.version);
  serialized_response += ' ';
  serialized_response +=
      std::to_string(static_cast<std::uint16_t>(response.status_code));
  serialized_response += ' ';
  serialized_response += StatusToString(response.status_code);
  serialized_response += "\r\n";

  for (const auto& field : response.headers.Fields()) {
    serialized_response += field.name;
    serialized_response += ": ";
    serialized_response += field.value;
    serialized_response += "\r\n";
  }

  serialized_response += "\r\n";

  serialized_response += response.body;

  return serialized_response;
}

}  // namespace http