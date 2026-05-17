#pragma once

#include<cstdint>
#include<vector>
#include<string>

namespace fast_route_engine {
namespace graph {

struct NodeInfo {
	double lat;
	double lon;
	uint32_t osm_id;
	uint32_t level;
};

struct Edge {
	uint32_t target;
	float weight;
	uint32_t original_edge_id;
};

class CSRGraph {
public:
	CSRGraph (): num_nodes_(0), num_edges_(0) {}

	void buildFromEdgeList(uint32_t num_nodes,
		const std::vector<std::pair<uint32_t, uint32_t>>& edges,
		const std::vector<float>& weights);

	uint32_t nodeCount() const { return num_nodes_; }
	uint32_t edgeCount() const { return num_edges_; }

	const std::vector<uint32_t>& offsets() const { return offsets_; }
	const std::vector<uint32_t>& targets() const { return targets_; }
	const std::vector<float>& weights() const { return weights_; }

	std::vector<Edge> getOutgoingEdges(uint32_t node) const;

	void addShortcut(uint32_t from, uint32_t to, float weight);
	void setNodeLevel(uint32_t node, uint32_t level);

	bool saveToBinary(const std::string& filename) const;
	static CSRGraph loadFromBinary(const std::string& filename);

	//static CSRGraph loadFromBinaryMmap(const std::string& filename);
private:
	uint32_t num_edges_;
	uint32_t num_nodes_;

	// CSR data
	std::vector<uint32_t> offsets_;
	std::vector<uint32_t> targets_;
	std::vector<float> weights_;

	std::vector<NodeInfo> node_info_;

	std::vector<uint32_t> levels_;
};

} // graph
} // fast_route_engine