#include "request_validation.h"

namespace http {

std::optional<ValidateRequestError> ValidateRequest(const Request& request) {
  if (request.method == Method::kUnknown) {
    return ValidateRequestError::kUnknownMethod;
  }

  if (request.version == Version::kUnknown) {
    return ValidateRequestError::kUnknownVersion;
  }
  
  return std::nullopt;
}

}  // namespace http