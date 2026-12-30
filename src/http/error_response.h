#ifndef HTTP_ERROR_RESPONSE_H_
#define HTTP_ERROR_RESPONSE_H_

#include "parser.h"
#include "request_validation.h"
#include "response.h"

namespace http {

[[nodiscard]] Response MakeErrorResponse(StatusCode error_code);

[[nodiscard]] StatusCode ToStatusCode(Parser::ErrorCode error_code);

[[nodiscard]] StatusCode ToStatusCode(ValidateRequestError error_code);

}  // namespace http

#endif