#include "connection.h"

#include "http/error_response.h"
#include "http/serialize_response.h"

std::optional<http::Request> Connection::HandleRead() noexcept {
  if (closed_ || close_after_reply_ || !IsReadable()) {
    return std::nullopt;
  }

  try {
    const auto data = socket_.Receive();

    if (!data) {
      closed_ = true;
      return std::nullopt;
    }

    if (!data->empty()) {
      return ProcessData(data.value());
    }

  } catch (...) {  // доработать исключения
    closed_ = true;
  }
  return std::nullopt;
}

std::optional<http::Request> Connection::ProcessData(std::string_view data) {
  switch (parser_.Parse(data)) {
    case http::Parser::Status::kDone: {
      http::Request request = parser_.TakeRequest().value();

      const auto error = ValidateRequest(request);
      if (error) {
        HandleResponse(MakeErrorResponse(ToStatusCode(error.value())), true);
        return std::nullopt;
      }

      return request;
    }
    case http::Parser::Status::kError:
      HandleResponse(MakeErrorResponse(ToStatusCode(parser_.Error().value())),
                     true);
      return std::nullopt;
    case http::Parser::Status::kNeedMoreData:
      return std::nullopt;
  }
  return std::nullopt;
}

void Connection::HandleWrite() noexcept {
  if (closed_ || !IsWritable()) {
    return;
  }
  try {
    closed_ = !socket_.Send(output_buffer_);

    if (output_buffer_.empty() && close_after_reply_) {
      closed_ = true;
    }
  } catch (...) {  // доработать исключения
    closed_ = true;
  }
}

// переделать
void Connection::HandleResponse(const http::Response& response,
                                bool close_after_reply) {
  http::Response prepered = response;
  close_after_reply_ = close_after_reply;
  if (close_after_reply) {
    prepered.headers.Add(http::Field{.name = "Connection", .value = "close"});
  } else {
    prepered.headers.Add(http::Field{.name = "Connection", .value = "open"});
  }
  output_buffer_ = SerializeResponse(prepered);
}