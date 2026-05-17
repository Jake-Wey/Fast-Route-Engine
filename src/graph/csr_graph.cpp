#include"graph/csr_graph.h"
#include<fstream>
#include<io.h>
#include<fcntl.h>
#include<sys/stat.h>

namespace fast_route_engine {
namespace graph {

void CSRGraph::buildFromEdgeList(uint32_t num_nodes,
		const std::vector<std::pair<uint32_t, uint32_t>>& edges,
		const std::vector<float>& weights) {
	num_nodes_ = num_nodes;
	num_edges_ = edges.size();

	offsets_.resize(num_nodes_ + 1, 0);
	targets_.resize(num_edges_);
	weights_.resize(num_edges_);

	std::vector<std::vector<std::pair<uint32_t, float>>> adj_list(num_nodes_);

	for (size_t i = 0; i < edges.size(); ++i) {
		uint32_t from = edges[i].first;
		uint32_t to = edges[i].second;
		adj_list[from].emplace_back(to, weights[i]);
	}

	uint32_t offset = 0;
	for (uint32_t i = 0; i < num_nodes_; ++i) {
		offsets_[i] = offset;
		for (const auto& edge : adj_list[i]) {
			targets_[offset] = edge.first;
			weights_[offset] = edge.second;
			++offset;
		}
	}
	offsets_[num_nodes_] = offset;

	levels_.resize(num_nodes_, 0);
	node_info_.resize(num_nodes_);
}

std::vector<Edge> CSRGraph::getOutgoingEdges(uint32_t node) const {
	std::vector<Edge> result;
	if (node >= num_nodes_) return result;

	for (uint32_t i = offsets_[node]; i < offsets_[node + 1]; ++i) {
		result.push_back({ targets_[i], weights_[i], i });
	}
	return result;
}

void CSRGraph::addShortcut(uint32_t from, uint32_t to, float weight) {
	offsets_.push_back(0);
	targets_.push_back(to);
	weights_.push_back(weight);
	++num_edges_;

	for (uint32_t i = num_nodes_; i > from; --i) {
		offsets_[i] = offsets_[i - 1];
	}
	for (uint32_t i = from + 1; i <= num_nodes_; ++i) {
		++offsets_[i];
	}
}

void CSRGraph::setNodeLevel(uint32_t node, uint32_t level) {
	if (node < num_nodes_) {
		levels_[node] = level;
	}
}

bool CSRGraph::saveToBinary(const std::string& filename) const {
	std::ofstream out(filename, std::ios::binary);
	if (!out) return false;

	out.write(reinterpret_cast<const char*>(&num_nodes_), sizeof(num_nodes_));
	out.write(reinterpret_cast<const char*>(&num_edges_), sizeof(num_edges_));

	out.write(reinterpret_cast<const char*>(offsets_.data()), offsets_.size() * sizeof(uint32_t));
	out.write(reinterpret_cast<const char*>(targets_.data()), targets_.size() * sizeof(uint32_t));
	out.write(reinterpret_cast<const char*>(weights_.data()), weights_.size() * sizeof(float));
	out.write(reinterpret_cast<const char*>(levels_.data()), levels_.size() * sizeof(uint32_t));

	return true;
}

CSRGraph CSRGraph::loadFromBinary(const std::string & filename) {
	CSRGraph graph;
	std::ifstream in(filename, std::ios::binary);
	if (!in) return graph;

	in.read(reinterpret_cast<char*>(&graph.num_nodes_), sizeof(graph.num_nodes_));
	in.read(reinterpret_cast<char*>(&graph.num_edges_), sizeof(graph.num_edges_));

	graph.offsets_.resize(graph.num_nodes_ + 1);
	graph.targets_.resize(graph.num_edges_);
	graph.weights_.resize(graph.num_edges_);
	graph.levels_.resize(graph.num_nodes_);

	in.read(reinterpret_cast<char*>(graph.offsets_.data()), graph.offsets_.size() * sizeof(uint32_t));
	in.read(reinterpret_cast<char*>(graph.targets_.data()), graph.targets_.size() * sizeof(uint32_t));
	in.read(reinterpret_cast<char*>(graph.weights_.data()), graph.weights_.size() * sizeof(float));
	in.read(reinterpret_cast<char*>(graph.levels_.data()), graph.levels_.size() * sizeof(uint32_t));

	return graph;
}
/*
CSRGraph CSRGraph::loadFromBinaryMmap(const std::string& filename) {
	CSRGraph graph;

	int fd = _open(filename.c_str(), _O_RDONLY);
	if (fd == -1) return graph;

	struct stat sb;
	if (fstat(fd, &sb) == -1) {
		close(fd);
		return graph;
	}

	void* mapped = mmap
}
*/
} // graph
} // fast_route_engine