#include "server/http_server.h"

namespace fast_route_engine {
namespace server {

HTTPServer::HTTPServer(int port)
	:port_(port) {}

HTTPServer::~HTTPServer() {
	stop();
}

void HTTPServer::start() {
	running_ = true;
}

void HTTPServer::stop() {
	running_ = false;
}
}
}