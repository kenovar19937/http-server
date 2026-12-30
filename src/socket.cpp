#include "socket.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/socket.h>

#include <array>
#include <cerrno>
#include <cstddef>
#include <stdexcept>
#include <system_error>

namespace {
int MakeNonBlock(int socket_fd) {
  int flags = fcntl(socket_fd, F_GETFL, 0);
  if (flags == -1) {
    return -1;
  }

  return fcntl(socket_fd, F_SETFL, flags | O_NONBLOCK);
}

std::string AddrToString(const sockaddr_storage& addr_storage) {
  const void* addr{};

  switch (addr_storage.ss_family) {
    case AF_INET:
      addr = &(reinterpret_cast<const sockaddr_in*>(&addr_storage))->sin_addr;
      break;
    case AF_INET6:
      addr = &(reinterpret_cast<const sockaddr_in6*>(&addr_storage))->sin6_addr;
      break;
    default:
      throw std::runtime_error("unknown address family");
  }

  char addr_char[INET6_ADDRSTRLEN];
  if (inet_ntop(addr_storage.ss_family, addr, addr_char, INET6_ADDRSTRLEN) ==
      nullptr) {
    const int error = errno;
    throw std::system_error(error, std::generic_category(), "inet_ntop failed");
  }

  return std::string{addr_char};
}
}  // namespace

bool Socket::Send(std::string& message) const {
  ssize_t bytes_sent =
      send(socket_fd_, message.data(), message.size(), MSG_NOSIGNAL);
  if (bytes_sent < 0) {
    const int error = errno;
    if (error == EINTR || error == EAGAIN || error == EWOULDBLOCK) {
      return true;
    }
    throw std::system_error(error, std::generic_category(), "send failed");
  }

  if (bytes_sent == 0) {
    return false;
  }

  message.erase(0, bytes_sent);
  return true;
}

[[nodiscard]] std::optional<std::string> Socket::Receive() const {
  std::array<char, 1024> buffer;
  ssize_t bytes_received = recv(socket_fd_, buffer.data(), buffer.size(), 0);

  if (bytes_received < 0) {
    const int error = errno;
    if (error == EINTR || error == EAGAIN || error == EWOULDBLOCK) {
      return std::string{};
    }
    throw std::system_error(error, std::generic_category(), "recv failed");
  }

  if (bytes_received == 0) {
    return std::nullopt;
  }

  return std::string(buffer.data(), static_cast<size_t>(bytes_received));
}

std::optional<AcceptedConnection> Socket::Accept(const Socket& listen_socket) {
  sockaddr_storage client_storage{};
  socklen_t client_size{sizeof(client_storage)};
  int socket_fd =
      accept(listen_socket.socket_fd_,
             reinterpret_cast<sockaddr*>(&client_storage), &client_size);

  if (socket_fd == -1) {
    const int error = errno;
    if (error == EINTR || error == EAGAIN || error == EWOULDBLOCK ||
        error == ECONNABORTED) {
      return std::nullopt;
    }
    throw std::system_error(error, std::generic_category(), "accept failed");
  }

  if (MakeNonBlock(socket_fd) == -1) {
    const int error = errno;
    close(socket_fd);
    throw std::system_error(error, std::generic_category(),
                            "MakeNonBlock failed");
  }

  return AcceptedConnection{.socket = Socket{socket_fd},
                            .addr_string = AddrToString(client_storage)};
}

Socket Socket::MakeListener(std::string_view port) {
  const std::string port_string{port};
  addrinfo hints{};

  hints.ai_flags = AI_PASSIVE;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_family = AF_UNSPEC;

  addrinfo* addr_list{};
  const int error_code =
      getaddrinfo(nullptr, port_string.data(), &hints, &addr_list);
  if (error_code != 0) {
    if (error_code == EAI_SYSTEM) {
      const int error = errno;
      throw std::system_error(error, std::generic_category(),
                              "getaddrinfo failed");
    }
    throw std::runtime_error(std::string{"getaddrinfo failed: "} +
                             gai_strerror(error_code));
  }

  int last_error{};

  for (addrinfo* p = addr_list; p != nullptr; p = p->ai_next) {
    int socket_fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);

    if (socket_fd == -1) {
      last_error = errno;
      continue;
    }

    if (bind(socket_fd, p->ai_addr, p->ai_addrlen) != 0) {
      last_error = errno;
      close(socket_fd);
      continue;
    }

    if (listen(socket_fd, SOMAXCONN) != 0) {
      last_error = errno;
      close(socket_fd);
      continue;
    }

    if (MakeNonBlock(socket_fd) == -1) {
      last_error = errno;
      close(socket_fd);
      continue;
    }

    freeaddrinfo(addr_list);
    return Socket{socket_fd};
  }

  freeaddrinfo(addr_list);

  if (last_error != 0) {
    throw std::system_error(last_error, std::generic_category(),
                            "listen socket create failed");
  }

  throw std::runtime_error("all socket from getaddrinfo failed");
}