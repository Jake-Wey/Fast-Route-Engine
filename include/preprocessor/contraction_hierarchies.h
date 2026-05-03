#pragma once

#include "graph/csr_graph.h"
#include<functional>

namespace fast_route_engine {
namespace preprocessor {

class ContractionHierarchies {
public:
	explicit ContractionHierarchies(graph::CSRGraph& graph);

	void preprocess();
	void setProgressCallback(std::function<void(int, int)> callback) {
		progress_callback_ = std::move(callback);
	}

	const std::vector<uint32_t>& getOrdering() const { return ordering_; }

private:
	std::vector<uint32_t> ordering_;
	graph::CSRGraph& graph_;
	std::vector<uint32_t> levels_;
	std::vector<bool> contracted_;

	std::function<void(int, int)> progress_callback_;

	int32_t computeEdgeDifference(uint32_t node);
	int32_t computeDeletedNeighbors(uint32_t node);
	int32_t computeSearchSpaceSize(uint32_t node);
	int32_t computeImportance(uint32_t node);

	void contractNode(uint32_t node);
	void addShortcut(uint32_t from, uint32_t to, float weight);
	bool checkForShortcut(uint32_t from, uint32_t via, uint32_t to, float via_weight);
	std::vector<std::pair<uint32_t, float>> findShortcuts(uint32_t node);
};
/*
class CHQuery {
public:
	explicit CHQuery(const graph::CSRGraph& graph);

	query::
};*/

}
}