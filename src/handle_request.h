#ifndef HANDLE_REQUEST_H_
#define HANDLE_REQUEST_H_

#include "http/request.h"
#include "http/response.h"

struct ResponseResult {
  http::Response response;
  bool close_after_reply{true};
};

ResponseResult HandleRequest(const http::Request& request);

#endif