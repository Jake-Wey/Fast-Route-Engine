#pragma once

#include "graph/csr_graph.h"
#include <iostream>
#include <sstream>
#include <atomic>

namespace fast_route_engine {
namespace server {
	
class HTTPServer {
public:
	HTTPServer(int port, const graph::CSRGraph& graph);
	~HTTPServer();

	void start();
	void stop();
private:
	int port_;
	std::atomic<bool> running_;
	const graph::CSRGraph& graph_;

	std::string handleRequest(const std::string& method,
							  const std::string& path,
							  const std::string& body);
	std::string handleRoute(const std::string& query);
	std::string handleHealth();
	std::string handleStats();

	std::string buildOptionsResponse();
	std::string buildJSONResponse(int status, const std::string& body);

	uint32_t findNearestNode(double lat, double lon);
	std::string pathToGeoJSON(const std::vector<uint32_t>& nodes);
};

} // namespace server
} // namesapce fastrouteengine