#pragma once

#include"graph/csr_graph.h"
#include<string>
#include<unordered_map>

namespace fast_route_engine {
namespace parser {

struct OSMNode {
	uint64_t osm_id;
	double lat;
	double lon;
};

struct OSMWay {
	uint64_t osm_id;
	std::vector<uint64_t> node_refs;
	std::string highway_type;
	bool one_way;
	float max_speed;
};

class OSMParser {
public:
	OSMParser() = default;

	bool parsePBF(const std::string &filename);
	bool parseXML(const std::string &filename);

	void printStats()const;

	graph::CSRGraph buildGraph() const;

	const std::vector<OSMWay>& ways() const { return ways_; }
	const std::vector<OSMNode>& nodes() const { return nodes_; }

private:
	std::vector<OSMNode> nodes_;
	std::vector<OSMWay> ways_;

	std::unordered_map<uint64_t, uint32_t> osm_to_internal_;

	float parseMaxSpeed(const std::string& speed_str) const;
	bool isRoadWorthy(const std::string& highway_type) const;
	double haversineDistance(double lat1, double lon1, double lat2, double lon2) const;
	float computeEdgeWeight(const OSMWay& way, double length) const;
};

} // parser
} // fast_route_engine