#ifndef SERIALIZE_RESPONSE_H_
#define SERIALIZE_RESPONSE_H_

#include <string>

#include "response.h"

namespace http {

[[nodiscard]] std::string SerializeResponse(const Response& response);

}

#endif