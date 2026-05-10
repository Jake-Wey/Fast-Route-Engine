#include "server/http_server.h"
#include "query/dijkstra.h"
#include <WinSock2.h>
#include <WS2tcpip.h>
#include <fstream>
#include <iomanip>

#pragma comment(lib, "ws2_32.lib")

#define _WINSOCK_DEPRECATED_NO_WARNINGS

namespace fast_route_engine {
namespace server {

HTTPServer::HTTPServer(int port, const graph::CSRGraph& graph)
	: port_(port), graph_(graph), running_(false) {}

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
	if (method == "OPTIONS") {
		return buildOptionsResponse();
	}

	if (path.find("/route") == 0) {
		size_t query_pos = path.find('?');
		if (query_pos != std::string::npos) {
			return handleRoute(path.substr(query_pos + 1));
		}
		return buildJSONResponse(400, R"({"error":"Missing query parameters"})");
	}

	if (path == "/health") {
		return handleHealth();
	}

	if (path == "/stats") {
		return handleStats();
	}

	if (path == "/" || path == "/index.html") {
		std::ifstream file("web/index.html");
		if (file) {
			std::stringstream ss;
			ss << file.rdbuf();
			std::string content = ss.str();
			return "HTTP/1.1 200 OK\r\n"
				"Content-Type: text/html\r\n"
				"Access-Control-Allow-Origin: *\r\n"
				"Content-Length: " + std::to_string(content.size()) +
				"\r\n\r\n" + content;
		}
	}

	return buildJSONResponse(404, R"({"error":"Not found"})");
}

std::string HTTPServer::buildOptionsResponse() {
	return "HTTP/1.1 204 No Centent\r\n"
		   "Access-Control-Allow-Origin: *\r\n"
		   "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
		   "Access-Control-Allow-Headers: Content-Type\r\n"
		   "\r\n";
}

std::string HTTPServer::handleRoute(const std::string& query) {
	double src_lat = 0, src_lon = 0, dst_lat = 0, dst_lon = 0;

	std::istringstream ss(query);
	std::string param;

	while (std::getline(ss, param, '&')) {
		size_t eq_pos = param.find('=');
		if (eq_pos == std::string::npos) continue;

		std::string key = param.substr(0, eq_pos);
		std::string value = param.substr(eq_pos + 1);

		if (key == "src") {
			size_t comma = value.find(',');
			if (comma != std::string::npos) {
				src_lat = std::stod(value.substr(0, comma));
				src_lon = std::stod(value.substr(comma + 1));
			}
		} else if (key == "dst") {
			size_t comma = value.find(',');
			if (comma != std::string::npos) {
				dst_lat = std::stod(value.substr(0, comma));
				dst_lon = std::stod(value.substr(comma + 1));
			}
		}
	}

	if (src_lat == 0 || dst_lat == 0) {
		return buildJSONResponse(400, R"({"error":"Invalid coordinates"})");
	}

	uint32_t src_node = findNearestNode(src_lat, src_lon);
	uint32_t dst_node = findNearestNode(dst_lat, dst_lon);

	if (src_node == UINT32_MAX || dst_node == UINT32_MAX) {
		return buildJSONResponse(404, R"({"error":"No nearby road found"})");
	}

	query::Dijkstra dijkstra(graph_);
	auto result = dijkstra.findShortestPath(src_node, dst_node);

	if (!result.found) {
		return buildJSONResponse(404, R"({"error":"No path found"})");
	}

	std::ostringstream response;
	response << std::fixed << std::setprecision(6);
	response << "{\n";
	response << " \"success\": true,\n";
	response << " \"distance_km\": " 
			 << (result.total_distance / 3600.0 * 50.0 / 1000.0) << ",\n";
	response << " \"time_seconds\": " << result.total_distance << ",\n";
	response << " \"path_length\": " << result.nodes.size() << ",\n";
	response << " \"geojson\": " << pathToGeoJSON(result.nodes) << "\n";
	response << "}";

	return buildJSONResponse(200, response.str());
}

std::string HTTPServer::buildJSONResponse(int status, const std::string& body) {
	std::string status_text;
	switch (status) {
		case 200: status_text = "OK"; break;
		case 400: status_text = "Bad Request"; break;
		case 404: status_text = "Not Found"; break;
		default: status_text = "Unknown"; break;
	}

	std::ostringstream response;
	response << "HTTP/1.1 " << status << " " << status_text << "\r\n";
	response << "Content-Type: application/json\r\n";
	response << "Access-Control-Allow-Origin: *\r\n";
	response << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
	response << "Access-Control-Allow-Headers: Content-Type\r\n";
	response << "Content-Length: " << body.size() << "\r\n";
	response << "\r\n";
	response << body;

	return response.str();
}

std::string HTTPServer::handleHealth() {
	return buildJSONResponse(200, R"({"status":"healthy"})");
}

std::string HTTPServer::handleStats() {
	std::ostringstream response;
	response << "{\n";
	response << " \"nodes\": " << graph_.nodeCount() << ",\n";
	response << " \"edges\": " << graph_.edgeCount() << "\n";
	response << "}";
	return buildJSONResponse(200, response.str());
}

uint32_t HTTPServer::findNearestNode(double lat, double lon) {
	return 0;
}

std::string HTTPServer::pathToGeoJSON(const std::vector<uint32_t>& nodes) {
	std::ostringstream geojson;
	geojson << std::fixed << std::setprecision(6);
	geojson << "{\n";
	geojson << "	\"type\": \"LineString\",\n";
	geojson << "	\"coordinates\": [\n";

	for (size_t i = 0; i < nodes.size(); ++i) {
		geojson << "	[0.0, 0.0]";
		if (i < nodes.size() - 1) geojson << ",";
		geojson << "\n";
	}

	geojson << "	]\n";
	geojson << "  }";

	return geojson.str();
}

} // namespace server
} // namespace fastrouteengine