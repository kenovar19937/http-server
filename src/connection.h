#ifndef CONNECTION_H_
#define CONNECTION_H_

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "http/parser.h"
#include "http/request.h"
#include "http/response.h"
#include "socket.h"

class Connection {
 public:
  Connection(Socket&& socket, std::string&& addres)
      : socket_{std::move(socket)}, addres_{std::move(addres)} {}

  Connection(Socket&& socket, const std::string& addres)
      : socket_{std::move(socket)}, addres_{addres} {}

  Connection(AcceptedConnection&& connection)
      : socket_{std::move(connection.socket)},
        addres_{std::move(connection.addr_string)} {}

  [[nodiscard]] std::optional<http::Request> HandleRead() noexcept;

  void HandleWrite() noexcept;

  void HandleResponse(http::Response response, bool close_after_reply);

  [[nodiscard]] bool IsClosed() const noexcept { return closed_; }

  [[nodiscard]] bool IsReadable() const noexcept {
    return output_buffer_.empty();
  }

  [[nodiscard]] bool IsWritable() const noexcept {
    return !output_buffer_.empty();
  }

 private:
  std::optional<http::Request> ProcessData(std::string_view data);

  http::Parser parser_;
  Socket socket_;
  std::string addres_;
  std::string output_buffer_;
  std::size_t bytes_sent_{};
  bool closed_{false};
  bool close_after_reply_{false};
};

#endif