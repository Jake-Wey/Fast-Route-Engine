#pragma once

#include "graph/csr_graph.h"
#include <queue>
#include <functional>

namespace fast_route_engine {
namespace query {
	
struct PathResult {
	std::vector<uint32_t> nodes;
	float total_distance;
	bool found;
};

class Dijkstra {
public:
	explicit Dijkstra(const graph::CSRGraph& graph);

	PathResult findShortestPath(uint32_t source, uint32_t target);
private:
	const graph::CSRGraph& graph_;
};

class BidirectionalDijkstra {
public:
	explicit BidirectionalDijkstra(const graph::CSRGraph& graph);

	PathResult findShortestPath(uint32_t source, uint32_t target);

private:
	const graph::CSRGraph& graph_;

	using PQElement = std::pair<float, uint32_t>;
	using PriorityQueue = std::priority_queue<PQElement, std::vector<PQElement>, std::greater<>>;
};

class AStar {
public:
	explicit AStar(const graph::CSRGraph& graph);

	PathResult findShortestPath(uint32_t source, uint32_t target);

	void setHeuristic(std::function<float(uint32_t, uint32_t)> heuristic) {
		heuristic_ = std::move(heuristic);
	}

private:
	const graph::CSRGraph& graph_;
	std::function<float(uint32_t, uint32_t)> heuristic_;

	float defaultHeuristic(uint32_t from, uint32_t to);
};

}
}