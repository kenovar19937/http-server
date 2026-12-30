#include "handle_request.h"

#include <fstream>
#include <stdexcept>
#include <string>

namespace {
std::string HandleGet(const std::string& target) {
  std::ifstream file{target};
  std::string result;
  file >> result;
  return result;
}

void HandlePost(const std::string& target, const std::string& body) {
  std::ofstream file{target, std::ios::app};

  if (!file) {
    throw std::runtime_error("HandlePost failed");
  }

  file << body;
}

}  // namespace

http::Response HandleRequest(const http::Request& request) {
  http::Response response;

  response.version = request.version;
  try {
    switch (request.method) {
      case http::Method::kGet:
        response.body = HandleGet(request.target);
        response.status_code = http::StatusCode::kOk;
        break;
      case http::Method::kPost:
        HandlePost(request.target, request.body);
        response.status_code = http::StatusCode::kCreated;
        break;
      case http::Method::kHead:
      case http::Method::kUnknown:
        response.status_code = http::StatusCode::kBadRequest;
        break;
    }
  } catch (...) {
    response.status_code = http::StatusCode::kInternalServerError;
  }

  return response;
}
