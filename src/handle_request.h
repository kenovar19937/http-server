#ifndef HANDLE_REQUEST_H_
#define HANDLE_REQUEST_H_

#include "http/request.h"
#include "http/response.h"

http::Response HandleRequest(const http::Request& request);

#endif