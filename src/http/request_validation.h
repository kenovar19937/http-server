#ifndef HTTP_REQUEST_VALIDATION_H_
#define HTTP_REQUEST_VALIDATION_H_

#include <cstdint>
#include <optional>

#include "request.h"

namespace http {

// длинное название
enum class ValidateRequestError : std::uint8_t {
  kUnknownMethod,
  kUnknownVersion
};

[[nodiscard]] std::optional<ValidateRequestError> ValidateRequest(
    const Request& request);

}  // namespace http

#endif