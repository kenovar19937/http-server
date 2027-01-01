#include "connection.h"

#include <iostream>
#include <system_error>

#include "http/error_response.h"
#include "http/serialize_response.h"

std::optional<http::Request> Connection::HandleRead() {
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

  } catch (const std::runtime_error& error) {
    std::cout << error.what() << '\n';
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

void Connection::HandleWrite() {
  if (closed_ || !IsWritable()) {
    return;
  }
  try {
    bytes_sent_ +=
        socket_.Send(std::string_view{output_buffer_}.substr(bytes_sent_));

    if (output_buffer_.size() == bytes_sent_) {
      output_buffer_.clear();
      bytes_sent_ = 0;

      if (close_after_reply_) {
        closed_ = true;
      }
    }
  } catch (const std::system_error& error) {
    std::cout << error.what() << '\n';
    closed_ = true;
  }
}

// переделать
void Connection::HandleResponse(http::Response response,
                                bool close_after_reply) {
  close_after_reply_ = close_after_reply;
  if (close_after_reply) {
    response.headers.Add(http::Field{.name = "Connection", .value = "close"});
  } else {
    response.headers.Add(http::Field{.name = "Connection", .value = "open"});
  }
  output_buffer_ = SerializeResponse(response);
}