#ifndef HTTP_VERSION_H_
#define HTTP_VERSION_H_

#include <cstdint>

namespace http {

enum class Version : std::uint8_t { kUnknown, k1_0, k1_1 };

}

#endif