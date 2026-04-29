#pragma once

#include<iostream>
#include<sstream>
#include<atomic>

namespace fast_route_engine {
namespace server {
	
class HTTPServer {
public:
	HTTPServer(int port);
	~HTTPServer();

	void start();
	void stop();
private:
	int port_;
	std::atomic<bool> running_;

	std::string handleRequest(const std::string& method,
		const std::string& path,
		const std::string& body);
};

}
}