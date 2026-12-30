#ifndef HTTP_RESPONSE_H_
#define HTTP_RESPONSE_H_

#include <cstdint>
#include <string>

#include "headers.h"
#include "version.h"

namespace http {

enum class StatusCode : std::uint16_t {
  kUnknown = 0,
  kOk = 200,
  kCreated = 201,
  kBadRequest = 400,
  kNotFound = 404,
  kContentTooLarge = 413,
  kUriTooLong = 414,
  kRequestHeaderFieldsTooLarge = 431,
  kInternalServerError = 500,
  kNotImplemented = 501,
  kServiceUnavailable = 503,
  kHttpVersionNotSupported = 505
};

struct Response {
  Version version{Version::kUnknown};
  StatusCode status_code{StatusCode::kUnknown};
  Headers headers;
  std::string body;
};

}  // namespace http

#endif