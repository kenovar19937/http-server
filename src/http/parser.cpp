#include "parser.h"

#include <algorithm>
#include <charconv>
#include <system_error>

namespace http {
namespace {

Method ParseMethod(std::string_view value) {
  if (value == "GET") {
    return Method::kGet;
  }
  if (value == "HEAD") {
    return Method::kHead;
  }
  if (value == "POST") {
    return Method::kPost;
  }
  return Method::kUnknown;
}

Version ParseVersion(std::string_view value) {
  if (value == "HTTP/1.0") {
    return Version::k1_0;
  }
  if (value == "HTTP/1.1") {
    return Version::k1_1;
  }
  return Version::kUnknown;
}

bool IsDigit(char symbol) { return symbol >= '0' && symbol <= '9'; }

bool IsVersion(std::string_view value) {
  if (value.size() != 8 || !value.starts_with("HTTP/")) {
    return false;
  }

  return IsDigit(value[5]) && value[6] == '.' && IsDigit(value[7]);
}

[[nodiscard]] std::optional<std::size_t> ParseContentLength(
    const Headers& headers) {
  const auto content_lengths{headers.FindAll("Content-length")};
  if (content_lengths.size() > 1) {
    return std::nullopt;
  }
  if (content_lengths.empty()) {
    return 0;
  }
  const char* const begin{content_lengths[0].data()};
  const char* const end{begin + content_lengths[0].size()};
  std::size_t content_length{};

  const auto [ptr_length, error_code] =
      std::from_chars(begin, end, content_length);

  if (ptr_length != end || error_code != std::errc{}) {
    return std::nullopt;
  }

  return content_length;
}

[[nodiscard]] bool IsFieldValue(std::string_view value) {
  return std::ranges::all_of(value, [](unsigned char symbol) {
    return symbol == '\t' || symbol == ' ' || (symbol >= '!' && symbol <= '~');
  });  // ascii 33-126
}

[[nodiscard]] bool IsLatinLetter(char symbol) {
  return (symbol >= 'A' && symbol <= 'Z') || (symbol >= 'a' && symbol <= 'z');
}

[[nodiscard]] bool IsToken(std::string_view value) {
  if (value.empty()) {
    return false;
  }

  constexpr std::string_view kAllowedSymbols{"!#$%&'*+-.^_`|~"};

  return std::ranges::all_of(value, [kAllowedSymbols](char symbol) {
    return IsLatinLetter(symbol) || IsDigit(symbol) ||
           (kAllowedSymbols.find(symbol) != std::string_view::npos);
  });
}

[[nodiscard]] std::string_view TrimSpaces(std::string_view value) {
  const auto begin{value.find_first_not_of(" \t")};
  if (begin == std::string_view::npos) {
    return std::string_view{};
  }

  const auto end{value.find_last_not_of(" \t")};
  return value.substr(begin, end - begin + 1);
}

[[nodiscard]] std::optional<Parser::ErrorCode> Validate(
    const Request& request) {
  const auto hosts = request.headers.FindAll("host");

  if (hosts.size() > 1) {
    return Parser::ErrorCode::kMultipleHost;
  }
  if (request.version == Version::k1_1 && hosts.size() != 1) {
    return Parser::ErrorCode::kMissingHost;
  }

  return std::nullopt;
}

}  // namespace

Parser::Status Parser::Parse(std::string_view new_data) {
  if (error_) {
    return Status::kError;
  }
  if (new_data.size() > kMaxBodySize) {
    return UpdateError(ErrorCode::kBodyTooLong);
  }
  buffer_ += new_data;

  if (state_ == State::kRequestLine) {
    Status status = ParseRequestLine();

    if (status != Status::kDone) {
      return status;
    }

    state_ = State::kHeaders;
  }

  if (state_ == State::kHeaders) {
    Status status = ParseHeaders();

    if (status != Status::kDone) {
      return status;
    }

    const auto error = Validate(request_);
    if (error) {
      return UpdateError(error.value());
    }

    const auto content_length = ParseContentLength(request_.headers);
    if (!content_length.has_value()) {
      return UpdateError(ErrorCode::kInvalidContentLength);
    }

    content_length_ = content_length.value();

    if (content_length_ > kMaxBodySize) {
      return UpdateError(ErrorCode::kBodyTooLong);
    }

    state_ = State::kMessageBody;
  }

  if (state_ == State::kMessageBody) {
    Status status = ParseBody();

    if (status != Status::kDone) {
      return status;
    }

    state_ = State::kDone;
  }

  return Status::kDone;
}

Parser::Status Parser::ParseRequestLine() {
  const auto line_end_pos{buffer_.find("\r\n")};
  if (line_end_pos == std::string::npos) {
    if (buffer_.size() > kMaxLineSize) {
      return UpdateError(ErrorCode::kRequestLineTooLong);
    }
    return Status::kNeedMoreData;
  }
  if (line_end_pos > kMaxLineSize) {
    return UpdateError(ErrorCode::kRequestLineTooLong);
  }

  const std::string_view request_line{buffer_.data(), line_end_pos};

  const auto method_end_pos{request_line.find(' ')};
  if (method_end_pos == std::string::npos) {
    return UpdateError(ErrorCode::kInvalidRequestLine);
  }

  const std::string_view method_line = request_line.substr(0, method_end_pos);
  if (!IsToken(method_line)) {
    return UpdateError(ErrorCode::kInvalidRequestLine);
  }

  const Method method = ParseMethod(method_line);

  const auto target_end_pos{request_line.find(' ', method_end_pos + 1)};
  if (target_end_pos == std::string::npos) {
    return UpdateError(ErrorCode::kInvalidRequestLine);
  }

  const std::string_view target = request_line.substr(
      method_end_pos + 1, target_end_pos - method_end_pos - 1);
  // дополнить проверку
  if (target.empty() || target.find('\n') != std::string_view::npos ||
      target.find('\t') != std::string_view::npos) {
    return UpdateError(ErrorCode::kInvalidRequestLine);
  }

  const std::string_view version_line = request_line.substr(target_end_pos + 1);
  if (!IsVersion(version_line)) {
    return UpdateError(ErrorCode::kInvalidRequestLine);
  }
  const Version version{ParseVersion(version_line)};

  request_.method = method;
  request_.target = std::string{target};
  request_.version = version;

  buffer_.erase(0, line_end_pos + 2);

  return Status::kDone;
}

Parser::Status Parser::ParseHeaders() {
  while (true) {
    const auto header_end_pos{buffer_.find("\r\n")};
    if (header_end_pos == std::string::npos) {
      if (buffer_.size() > kMaxLineSize) {
        return UpdateError(ErrorCode::kHeaderLineTooLong);
      }
      return Status::kNeedMoreData;
    }
    std::string_view header_line{
        std::string_view{buffer_}.substr(0, header_end_pos)};

    if (header_line.empty()) {
      buffer_.erase(0, 2);
      return Status::kDone;
    }

    if (request_.headers.Size() >= kMaxHeadersCount) {
      return UpdateError(ErrorCode::kTooManyHeaders);
    }
    if (header_line.size() > kMaxLineSize) {
      return UpdateError(ErrorCode::kHeaderLineTooLong);
    }

    const auto colon_pos{header_line.find(':')};
    if (colon_pos == std::string_view::npos) {
      return UpdateError(ErrorCode::kInvalidHeader);
    }

    std::string_view name{header_line.substr(0, colon_pos)};
    if (!IsToken(name)) {
      return UpdateError(ErrorCode::kInvalidHeader);
    }

    std::string_view value{TrimSpaces(header_line.substr(colon_pos + 1))};
    if (!IsFieldValue(value)) {
      return UpdateError(ErrorCode::kInvalidHeader);
    }

    request_.headers.Add(
        {.name = std::string{name}, .value = std::string{value}});
    buffer_.erase(0, header_end_pos + 2);
  }
}

Parser::Status Parser::ParseBody() {
  if (buffer_.size() < content_length_) {
    return Status::kNeedMoreData;
  }

  request_.body = buffer_.substr(0, content_length_);
  buffer_.erase(0, content_length_);

  return Status::kDone;
}

}  // namespace http