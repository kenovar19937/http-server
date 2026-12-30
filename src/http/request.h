#ifndef HTTP_REQUEST_H_
#define HTTP_REQUEST_H_

#include <cstdint>
#include <string>

#include "headers.h"
#include "version.h"

namespace http {

enum class Method : std::uint8_t { kUnknown, kGet, kHead, kPost };

struct Request {
  Method method{Method::kUnknown};
  std::string target;
  Version version{Version::kUnknown};
  Headers headers;
  std::string body;
};

}  // namespace http

#endif