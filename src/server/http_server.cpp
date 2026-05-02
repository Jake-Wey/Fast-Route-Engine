#include<WinSock2.h>
#include<WS2tcpip.h>

#include "server/http_server.h"

#pragma comment(lib, "ws2_32.lib")

#define _WINSOCK_DEPRECATED_NO_WARNINGS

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
	if (wsaResult) {
		std::cerr << "WSAStartup failed:" << wsaResult << std::endl;
		return;
	}

	SOCKET server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (server_fd == INVALID_SOCKET) {
		std::cerr << "Failed to create socket:" << WSAGetLastError() << std::endl;
		WSACleanup();
		return;
	}

	sockaddr_in address;
	address.sin_family = AF_INET;
	address.sin_port = htons(port_);
	address.sin_addr.S_un.S_addr = inet_addr("127.0.0.1");

	if (bind(server_fd, (sockaddr*)&address, sizeof(address)) == -1) {
		std::cerr << "Failed to bind to port:" << port_ << std::endl;
		closesocket(server_fd);
		return;
	}

	if (listen(server_fd, 10) == -1) {
		std::cerr << "Failed to listen" << std::endl;
		closesocket(server_fd);
		return;
	}

	std::cout << "FastRouteEngine server listening on port:" << port_ << std::endl;
	std::cout << "API endpoints:" << std::endl;
	std::cout << "  GET /route?src=lat1,lon1&dst=lat2,lon2" << std::endl;
	std::cout << "  GET /health" << std::endl;
	std::cout << "  GET /stats" << std::endl;

	while (running_) {
		sockaddr client_addr;
		socklen_t client_len = sizeof(client_addr);

		SOCKET sockCli = accept(server_fd, &client_addr, &client_len);
		if (sockCli == -1) continue;

		char buffer[4096] = { 0 };
		if (recv(sockCli, buffer, sizeof(buffer)-1, 0) == -1) {
			closesocket(sockCli);
			continue;
		}

		std::istringstream request(buffer);
		std::string method, path, version;
		request >> method >> path >> version;

		std::string body;
		std::string line;
		bool in_body = false;
		while (std::getline(request, line)) {
			if (in_body) {
				body += line;
			}
			if (line == "\r" || line.empty()) {
				in_body = true;
			}
		}

		std::string response = handleRequest(method, path, body);

		send(sockCli, response.c_str(), response.size(), 0);
		closesocket(sockCli);
	}

	closesocket(server_fd);
}

void HTTPServer::stop() {
	running_ = false;
}

std::string HTTPServer::handleRequest(const std::string& method,
	const std::string& path,
	const std::string& body) {
	return "临时服务器响应！";
}
}
}