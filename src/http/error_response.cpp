#include "error_response.h"

#include <stdexcept>

namespace http {

StatusCode ToStatusCode(Parser::ErrorCode error_code) {
  switch (error_code) {
    case Parser::ErrorCode::kInvalidContentLength:
    case Parser::ErrorCode::kInvalidHeader:
    case Parser::ErrorCode::kInvalidRequestLine:
    case Parser::ErrorCode::kMissingHost:
    case Parser::ErrorCode::kMultipleHost:
      return StatusCode::kBadRequest;
    case Parser::ErrorCode::kBodyTooLong:
      return StatusCode::kContentTooLarge;
    case Parser::ErrorCode::kRequestLineTooLong:
      return StatusCode::kUriTooLong;
    case Parser::ErrorCode::kHeaderLineTooLong:
    case Parser::ErrorCode::kTooManyHeaders:
      return StatusCode::kRequestHeaderFieldsTooLarge;
  }

  throw std::logic_error{"Unknonw Parser::ErrorCode"};
}

StatusCode ToStatusCode(ValidateRequestError error_code) {
  switch (error_code) {
    case ValidateRequestError::kUnknownMethod:
      return StatusCode::kNotImplemented;
    case ValidateRequestError::kUnknownVersion:
      return StatusCode::kHttpVersionNotSupported;
  }
  throw std::logic_error{"Unknonw ValidateRequestError"};
}

Response MakeErrorResponse(StatusCode error_code) {
  Response response;
  response.version = Version::k1_1;
  response.status_code = error_code;

  response.headers.Add(Field{.name = "Connection", .value = "close"});
  response.headers.Add(Field{.name = "Content-Length", .value = "0"});

  return response;
}

}  // namespace http