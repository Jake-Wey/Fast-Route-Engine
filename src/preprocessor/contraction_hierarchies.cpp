#include"preprocessor/contraction_hierarchies.h"
#include"query/dijkstra.h"
#include<queue>

namespace fast_route_engine {
namespace preprocessor {

ContractionHierarchies::ContractionHierarchies(graph::CSRGraph& graph)
	: graph_(graph), progress_callback_(nullptr) {
	uint32_t n = graph_.nodeCount();
	levels_.resize(n, 0);
	contracted_.resize(n, false);
	ordering_.reserve(n);
}

void ContractionHierarchies::preprocess() {
	uint32_t n = graph_.nodeCount();

	using PQElement = std::pair<int32_t, uint32_t>;
	std::priority_queue<PQElement, std::vector<PQElement>, std::greater<>> pq;

	for (uint32_t i = 0; i < n; ++i) {
		int32_t importance = computeImportance(i);
		pq.emplace(importance, i);
	}

	uint32_t current_level = 0;

	while (!pq.empty()) {
		auto [importance, node] = pq.top();
		pq.pop();

		if (contracted_[node]) continue;

		int32_t new_importance = computeImportance(node);
		if (!pq.empty() && new_importance > pq.top().first) {
			pq.emplace(new_importance, node);
			continue;
		}

		contractNode(node);
		levels_[node] = current_level++;
		contracted_[node] = true;
		ordering_.push_back(node);

		if (progress_callback_) {
			progress_callback_(current_level, n);
		}
	}

	for (uint32_t i = 0; i < n; ++i) {
		graph_.setNodeLevel(i, levels_[i]);
	}
}

int32_t ContractionHierarchies::computeImportance(uint32_t node) {
	return computeEdgeDifference(node) +
		computeDeletedNeighbors(node) * 2 +
		computeSearchSpaceSize(node);
}

int32_t ContractionHierarchies::computeEdgeDifference(uint32_t node) {
    auto shortcuts = findShortcuts(node);
    int32_t shortcuts_added = shortcuts.size();

    auto edges = graph_.getOutgoingEdges(node);
    int32_t edges_removed = 0;
    for (const auto& e : edges) {
        if (!contracted_[e.target]) {
            ++edges_removed;
        }
    }

    return shortcuts_added - edges_removed;
}

int32_t ContractionHierarchies::computeDeletedNeighbors(uint32_t node) {
    int32_t count = 0;
    auto edges = graph_.getOutgoingEdges(node);
    for (const auto& e : edges) {
        if (contracted_[e.target]) {
            ++count;
        }
    }
    return count;
}

int32_t ContractionHierarchies::computeSearchSpaceSize(uint32_t node) {
    return 0;
}

void ContractionHierarchies::contractNode(uint32_t node) {
    auto shortcuts = findShortcuts(node);
    for (const auto& [target, weight] : shortcuts) {
        addShortcut(node, target, weight);
    }
}

void ContractionHierarchies::addShortcut(uint32_t from, uint32_t to, float weight) {
    graph_.addShortcut(from, to, weight);
}

std::vector<std::pair<uint32_t, float>> ContractionHierarchies::findShortcuts(uint32_t node) {
    std::vector<std::pair<uint32_t, float>> shortcuts;

    auto out_edges = graph_.getOutgoingEdges(node);

    std::vector<std::pair<uint32_t, float>> incoming;
    std::vector<std::pair<uint32_t, float>> outgoing;

    for (const auto& e : out_edges) {
        if (!contracted_[e.target]) {
            outgoing.emplace_back(e.target, e.weight);
        }
    }

    for (const auto& [neighbor, weight] : outgoing) {
        for (const auto& [other_neighbor, other_weight] : outgoing) {
            if (neighbor == other_neighbor) continue;

            float via_weight = weight + other_weight;

            bool need_shortcut = true;
            float threshold = via_weight;

            std::vector<float> dist(graph_.nodeCount(), std::numeric_limits<float>::infinity());
            std::priority_queue<std::pair<float, uint32_t>,
                std::vector<std::pair<float, uint32_t>>,
                std::greater<>> pq;

            dist[neighbor] = 0.0f;
            pq.emplace(0.0f, neighbor);

            int hops = 0;
            const int max_hops = 5;

            while (!pq.empty() && hops < max_hops) {
                auto [d, u] = pq.top();
                pq.pop();

                if (d > threshold) break;
                if (u == other_neighbor && d < via_weight) {
                    need_shortcut = false;
                    break;
                }

                auto edges = graph_.getOutgoingEdges(u);
                for (const auto& e : edges) {
                    if (e.target == node || contracted_[e.target]) continue;
                    float new_dist = d + e.weight;
                    if (new_dist < dist[e.target] && new_dist < threshold) {
                        dist[e.target] = new_dist;
                        pq.emplace(new_dist, e.target);
                    }
                }
                ++hops;
            }

            if (need_shortcut) {
                shortcuts.emplace_back(other_neighbor, via_weight);
            }
        }
    }

    return shortcuts;
}

}
}