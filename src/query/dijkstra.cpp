#include"query/dijkstra.h"
#include<queue>

namespace fast_route_engine {
namespace query {

Dijkstra::Dijkstra(const graph::CSRGraph& graph) : graph_(graph) {}

PathResult Dijkstra::findShortestPath(uint32_t source, uint32_t target) {
	PathResult result;
	result.found = false;
	result.total_distance = std::numeric_limits<float>::infinity();

	const uint32_t n = graph_.nodeCount();
	if (source >= n || target >= n) return result;

	std::vector<float> dist(n, std::numeric_limits<float>::infinity());
    std::vector<uint32_t> prev(n, std::numeric_limits<uint32_t>::max());

    using PQElement = std::pair<float, uint32_t>;
    std::priority_queue<PQElement, std::vector<PQElement>, std::greater<>> pq;

    dist[source] = 0.0f;
    pq.emplace(0.0f, source);

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();

        if (d > dist[u]) continue;
        if (u == target) break;

        auto edges = graph_.getOutgoingEdges(u);
        for (const auto& edge : edges) {
            float new_dist = dist[u] + edge.weight;
            if (new_dist < dist[edge.target]) {
                dist[edge.target] = new_dist;
                prev[edge.target] = u;
                pq.emplace(new_dist, edge.target);
            }
        }
    }

    if (dist[target] < std::numeric_limits<float>::infinity()) {
        result.found = true;
        result.total_distance = dist[target];

        for (uint32_t v = target; v != std::numeric_limits<uint32_t>::max(); v = prev[v]) {
            result.nodes.push_back(v);
        }
        std::reverse(result.nodes.begin(), result.nodes.end());
    }

    return result;
}

BidirectionalDijkstra::BidirectionalDijkstra(const graph::CSRGraph& graph) : graph_(graph) {}

PathResult BidirectionalDijkstra::findShortestPath(uint32_t source, uint32_t target) {
    PathResult result;
    result.found = false;
    result.total_distance = std::numeric_limits<float>::infinity();

    const uint32_t n = graph_.nodeCount();
    if (source >= n || target >= n) return result;

    std::vector<float> dist_fwd(n, std::numeric_limits<float>::infinity());
    std::vector<float> dist_bwd(n, std::numeric_limits<float>::infinity());
    std::vector<uint32_t> prev_fwd(n, std::numeric_limits<uint32_t>::max());
    std::vector<uint32_t> prev_bwd(n, std::numeric_limits<uint32_t>::max());
    std::vector<bool> visited_fwd(n, false);
    std::vector<bool> visited_bwd(n, false);

    PriorityQueue pq_fwd, pq_bwd;

    dist_fwd[source] = 0.0f;
    dist_bwd[target] = 0.0f;
    pq_fwd.emplace(0.0f, source);
    pq_bwd.emplace(0.0f, target);

    float best_distance = std::numeric_limits<float>::infinity();
    uint32_t meeting_point = std::numeric_limits<uint32_t>::max();

    while (!pq_fwd.empty() || !pq_bwd.empty()) {
        if (!pq_fwd.empty()) {
            auto [d, u] = pq_fwd.top();
            pq_fwd.pop();

            if (d > dist_fwd[u]) continue;

            visited_fwd[u] = true;

            if (visited_bwd[u]) {
                float total = dist_fwd[u] + dist_bwd[u];
                if (total < best_distance) {
                    best_distance = total;
                    meeting_point = u;
                }
            }

            if (d > best_distance) break;

            auto edges = graph_.getOutgoingEdges(u);
            for (const auto& edge : edges) {
                float new_dist = dist_fwd[u] + edge.weight;
                if (new_dist < dist_fwd[edge.target]) {
                    dist_fwd[edge.target] = new_dist;
                    prev_fwd[edge.target] = u;
                    pq_fwd.emplace(new_dist, edge.target);
                }
            }
        }

        if (!pq_bwd.empty()) {
            auto [d, u] = pq_bwd.top();
            pq_bwd.pop();

            if (d > dist_bwd[u]) continue;

            visited_bwd[u] = true;

            if (visited_fwd[u]) {
                float total = dist_fwd[u] + dist_bwd[u];
                if (total < best_distance) {
                    best_distance = total;
                    meeting_point = u;
                }
            }

            if (d > best_distance) break;

            auto edges = graph_.getOutgoingEdges(u);
            for (const auto& edge : edges) {
                float new_dist = dist_bwd[u] + edge.weight;
                if (new_dist < dist_bwd[edge.target]) {
                    dist_bwd[edge.target] = new_dist;
                    prev_bwd[edge.target] = u;
                    pq_bwd.emplace(new_dist, edge.target);
                }
            }
        }
    }

    if (meeting_point != std::numeric_limits<uint32_t>::max()) {
        result.found = true;
        result.total_distance = best_distance;

        std::vector<uint32_t> fwd_path;
        for (uint32_t v = meeting_point; v != source; v = prev_fwd[v]) {
            fwd_path.push_back(v);
        }
        fwd_path.push_back(source);
        std::reverse(fwd_path.begin(), fwd_path.end());

        for (uint32_t v = prev_bwd[meeting_point]; v != target; v = prev_bwd[v]) {
            result.nodes.push_back(v);
        }
        result.nodes.push_back(target);
        std::reverse(result.nodes.begin(), result.nodes.end());

        result.nodes.insert(result.nodes.begin(), fwd_path.begin(), fwd_path.end());
    }

    return result;
}

AStar::AStar(const graph::CSRGraph& graph)
    : graph_(graph), heuristic_(nullptr) {}

float AStar::defaultHeuristic(uint32_t from, uint32_t to) {
    return 0.0f;
}

PathResult AStar::findShortestPath(uint32_t source, uint32_t target) {
    PathResult result;
    result.found = false;
    result.total_distance = std::numeric_limits<float>::infinity();

    const uint32_t n = graph_.nodeCount();
    if (source >= n || target >= n) return result;

    auto h = heuristic_ ? heuristic_ : [this](uint32_t a, uint32_t b) {
        return this->defaultHeuristic(a, b);
    };

    std::vector<float> g_score(n, std::numeric_limits<float>::infinity());
    std::vector<float> f_score(n, std::numeric_limits<float>::infinity());
    std::vector<uint32_t> prev(n, std::numeric_limits<uint32_t>::max());

    using PQElement = std::pair<float, uint32_t>;
    std::priority_queue<PQElement, std::vector<PQElement>, std::greater<>> pq;

    g_score[source] = 0.0f;
    f_score[source] = h(source, target);
    pq.emplace(f_score[source], source);

    while (!pq.empty()) {
        auto [f, u] = pq.top();
        pq.pop();

        if (u == target) {
            result.found = true;
            result.total_distance = g_score[target];

            for (uint32_t v = target; v != std::numeric_limits<uint32_t>::max(); v = prev[v]) {
                result.nodes.push_back(v);
            }
            std::reverse(result.nodes.begin(), result.nodes.end());
            return result;
        }

        if (f > f_score[u]) continue;

        auto edges = graph_.getOutgoingEdges(u);
        for (const auto& edge : edges) {
            float tentative_g = g_score[u] + edge.weight;
            if (tentative_g < g_score[edge.target]) {
                prev[edge.target] = u;
                g_score[edge.target] = tentative_g;
                f_score[edge.target] = tentative_g + h(edge.target, target);
                pq.emplace(f_score[edge.target], edge.target);
            }
        }
    }

    return result;
}

} // query
} // fast_route_engine