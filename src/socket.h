#ifndef SOCKET_H_
#define SOCKET_H_

#include <unistd.h>

#include <optional>
#include <string>
#include <string_view>
#include <utility>

struct AcceptedConnection;

class Socket {
 public:
  Socket() = default;

  Socket(const Socket&) = delete;

  Socket& operator=(const Socket&) = delete;

  Socket(Socket&& socket) noexcept
      : socket_fd_(std::exchange(socket.socket_fd_, -1)) {}

  Socket& operator=(Socket&& socket) noexcept {
    if (this != &socket) {
      ChangeFd(std::exchange(socket.socket_fd_, -1));
    }
    return *this;
  }

  ~Socket() { ChangeFd(-1); }

  [[nodiscard]] int GetFd() const noexcept { return socket_fd_; }

  [[nodiscard]] static std::optional<AcceptedConnection> Accept(
      const Socket& listen_socket);

  [[nodiscard]] static Socket MakeListener(std::string_view port);

  [[nodiscard]] std::size_t Send(std::string_view message) const;

  [[nodiscard]] std::optional<std::string> Receive() const;

 private:
  int socket_fd_{-1};

  explicit Socket(int socket_fd) : socket_fd_{socket_fd} {}

  void ChangeFd(int new_fd) {
    if (socket_fd_ != -1) {
      close(socket_fd_);
    }
    socket_fd_ = new_fd;
  }
};

// стоит ли занести в public Socket
struct AcceptedConnection {
  Socket socket;
  std::string addr_string;
};

#endif