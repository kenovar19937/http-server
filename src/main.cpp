#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "connection.h"
#include "handle_request.h"
#include "socket.h"

//
int main() {
  constexpr std::string kPort = "2000";

  try {
    Socket listen_socket = Socket::MakeListener(kPort);

    std::cout << "server start listen\n";

    std::vector<Connection> connections;

    while (true) {
      auto result = Socket::Accept(listen_socket);
      if (result) {
        std::cout << "connect: " << result->addr_string << '\n';
        connections.emplace_back(std::move(result.value()));
      }
      for (std::size_t i{}; i < connections.size(); i++) {
        if (connections[i].IsClosed()) {
          connections.erase(connections.begin() + i);
          continue;
        }
        if (connections[i].IsReadable()) {
          const auto request = connections[i].HandleRead();
          if (request.has_value()) {
            ResponseResult result = HandleRequest(request.value());
            connections[i].HandleResponse(result.response,
                                          result.close_after_reply);
          }
        }
        if (connections[i].IsWritable()) {
          connections[i].HandleWrite();
        }
      }
    }
  } catch (const std::exception& error) {
    std::cerr << "server error: " << error.what() << "\n";
    return 1;
  } catch (...) {
    std::cerr << "unknown error\n";
    return 1;
  }
}