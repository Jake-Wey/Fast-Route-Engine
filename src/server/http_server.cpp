#include<WinSock2.h>
#include<WS2tcpip.h>

#include "server/http_server.h"

#pragma comment(lib, "ws2_32.lib")

namespace fast_route_engine {
namespace server {

HTTPServer::HTTPServer(int port)
	:port_(port) {}

HTTPServer::~HTTPServer() {
	stop();
}

void HTTPServer::start() {
	running_ = true;

	WSADATA wsaData;
	int wsaResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (wsaResult != 0) {
		std::cerr << "WSAStartup failed:" << wsaResult << std::endl;
		return;
	}

	SOCKET server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (server_fd == INVALID_SOCKET) {
		std::cerr << "Failed to create socket:" << WSAGetLastError() << std::endl;
		WSACleanup();
		return;
	}

	closesocket(server_fd);
}

void HTTPServer::stop() {
	running_ = false;
}
}
}