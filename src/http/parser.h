#ifndef HTTP_PARSER_H_
#define HTTP_PARSER_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "request.h"

namespace http {

class Parser {
 private:
  enum class State : std::uint8_t {
    kRequestLine,
    kHeaders,
    kMessageBody,
    kDone,
  };

 public:
  enum class [[nodiscard]] Status : std::uint8_t {
    kDone,
    kNeedMoreData,
    kError
  };

  enum class [[nodiscard]] ErrorCode : std::uint8_t {
    kRequestLineTooLong,
    kHeaderLineTooLong,
    kTooManyHeaders,
    kBodyTooLong,
    kInvalidRequestLine,
    kInvalidHeader,
    kInvalidContentLength,
    kMultipleHost,
    kMissingHost
  };

  [[nodiscard]] std::optional<ErrorCode> Error() const { return error_; }

  // стоит ли вынести в .cpp
  [[nodiscard]] std::optional<Request> TakeRequest() {
    if (state_ != State::kDone) {
      return std::nullopt;
    }

    state_ = State::kRequestLine;
    content_length_ = 0;
    return std::exchange(request_, Request{});
  }

  Status Parse(std::string_view new_data);

 private:
  Status ParseRequestLine();

  Status ParseHeaders();

  Status ParseBody();

  Status UpdateError(ErrorCode error_code) {
    error_ = error_code;
    return Status::kError;
  }

  static constexpr std::size_t kMaxLineSize{8192};
  static constexpr std::size_t kMaxHeadersCount{128};
  static constexpr std::size_t kMaxBodySize{1048576};

  State state_{State::kRequestLine};
  std::string buffer_;
  Request request_;
  std::optional<ErrorCode> error_;
  std::size_t content_length_{};
};

}  // namespace http

#endif