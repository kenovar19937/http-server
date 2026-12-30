#include "handle_request.h"

#include <fstream>
#include <stdexcept>
#include <string>

namespace {
std::string HandleGet(const std::string& target) {
  std::ifstream file{"data/" + target};
  std::string result;
  file >> result;
  return result;
}

void HandlePost(const std::string& target, const std::string& body) {
  std::ofstream file{"data/" + target, std::ios::app};

  if (!file) {
    throw std::runtime_error("HandlePost failed");
  }

  file << body;
}

}  // namespace

ResponseResult HandleRequest(const http::Request& request) {
  ResponseResult result;

  result.response.version = request.version;
  try {
    switch (request.method) {
      case http::Method::kGet:
        result.response.body = HandleGet(request.target);
        result.response.status_code = http::StatusCode::kOk;
        result.close_after_reply = false;
        break;
      case http::Method::kPost:
        HandlePost(request.target, request.body);
        result.response.status_code = http::StatusCode::kCreated;
        result.close_after_reply = false;
        break;
      case http::Method::kHead:
      case http::Method::kUnknown:
        result.response.status_code = http::StatusCode::kBadRequest;
        result.close_after_reply = true;
        break;
    }
  } catch (...) {
    result.response.status_code = http::StatusCode::kInternalServerError;
    result.close_after_reply = true;
  }

  if (request.version == http::Version::k1_0) {
    result.close_after_reply = true;
  }

  return result;
}
