#include"parser/osm_parser.h"
#include<iostream>
#include<fstream>
#include<unordered_set>
#include<cmath>

namespace fast_route_engine {
namespace parser {
namespace {
    constexpr double EARTH_RADIUS_KM = 6371.0;
    constexpr double PI = 3.14159265358979323846;

    const std::vector<std::string> ROAD_TYPES = {
        "motorway", "motorway_link",
        "trunk", "trunk_link",
        "primary", "primary_link",
        "secondary", "secondary_link",
        "tertiary", "tertiary_link",
        "residential", "living_street",
        "service", "unclassified"
    };

    const std::unordered_map<std::string, float> DEFAULT_SPEEDS = {
    {"motorway", 120.0f},
    {"motorway_link", 80.0f},
    {"trunk", 100.0f},
    {"trunk_link", 60.0f},
    {"primary", 80.0f},
    {"primary_link", 60.0f},
    {"secondary", 60.0f},
    {"secondary_link", 50.0f},
    {"tertiary", 50.0f},
    {"tertiary_link", 40.0f},
    {"residential", 40.0f},
    {"living_street", 20.0f},
    {"service", 30.0f},
    {"unclassified", 40.0f}
    };
}

bool OSMParser::parseXML(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << filename << std::endl;
        return false;
    }

    std::string line;
    OSMWay current_way;
    bool in_way = false;
//    bool in_node = false;

    while (std::getline(file, line)) {
        if (line.find("<node") != std::string::npos) {
            OSMNode node;

            auto id_pos = line.find("id=\"");
            if (id_pos != std::string::npos) {
                size_t start = id_pos + 4;
                size_t end = line.find("\"", start);
                node.osm_id = std::stoull(line.substr(start, end - start));
            }

            auto lat_pos = line.find("lat=\"");
            if (lat_pos != std::string::npos) {
                size_t start = lat_pos + 5;
                size_t end = line.find("\"", start);
                node.lat = std::stod(line.substr(start, end - start));
            }

            auto lon_pos = line.find("lat=\"");
            if (lon_pos != std::string::npos) {
                size_t start = lon_pos + 5;
                size_t end = line.find("\"", start);
                node.lon = std::stod(line.substr(start, end - start));
            }

            nodes_.push_back(node);
        }
        else if (line.find("<way") != std::string::npos) {
            in_way = true;
            current_way = OSMWay();
            current_way.max_speed = -1;
            current_way.one_way = false;

            auto id_pos = line.find("id=\"");
            if (id_pos != std::string::npos) {
                size_t start = id_pos + 4;
                size_t end = line.find("\"", start);
               current_way.osm_id = std::stoull(line.substr(start, end - start));
            }
        }
        else if (in_way && line.find("<nd ref=\"") != std::string::npos) {
            auto ref_pos = line.find("ref=\"");
            if (ref_pos != std::string::npos) {
                size_t start = ref_pos + 5;
                size_t end = line.find("\"", start);
                uint64_t ref = std::stoull(line.substr(start, end - start));
                current_way.node_refs.push_back(ref);
            }
        }
        else if (in_way && line.find("<tag k=\"highway\"") != std::string::npos) {
            auto v_pos = line.find("v=\"");
            if (v_pos != std::string::npos) {
                size_t start = v_pos + 3;
                size_t end = line.find("\"", start);
                current_way.highway_type = line.substr(start, end - start);
            }
        }
        else if (in_way && line.find("<tag k=\"oneway\"") != std::string::npos) {
            auto v_pos = line.find("v=\"");
            if (v_pos != std::string::npos) {
                size_t start = v_pos + 3;
                size_t end = line.find("\"", start);
                std::string value = line.substr(start, end - start);
                current_way.one_way = (value == "yes");
            }
        }
        else if (in_way && line.find("<tag k=\"maxspeed\"") != std::string::npos) {
            auto v_pos = line.find("v=\"");
            if (v_pos != std::string::npos) {
                size_t start = v_pos + 3;
                size_t end = line.find("\"", start);
                std::string value = line.substr(start, end - start);
                current_way.max_speed = parseMaxSpeed(value);
            }
        }
        else if (line.find("</way>") != std::string::npos) {
            in_way = false;
            if (isRoadWorthy(current_way.highway_type)) {
                ways_.push_back(current_way);
            }
        }
    }
}

bool OSMParser::parsePBF(const std::string& filename) {
    std::cout << "PBF parsing requires libosmium. Using XML fallback or placeholder." << std::endl;
    std::cout << "To parse PBF files, install libosmium and link against it." << std::endl;
    return false;
}

float OSMParser::parseMaxSpeed(const std::string& speed_str) const {
    if (speed_str.empty()) return -1.0f;

    std::string cleaned;
    for (char c : speed_str) {
        if (std::isdigit(c) || c == '.') {
            cleaned += c;
        }
        else if (c == ' ' && !cleaned.empty()) {
            break;
        }
    }

    if (cleaned.empty()) return -1.0f;

    try {
        return std::stof(cleaned);
    }
    catch (...) {
        return -1.0f;
    }
}

bool OSMParser::isRoadWorthy(const std::string& highway_type) const {
    return std::find(ROAD_TYPES.begin(), ROAD_TYPES.end(), highway_type) != ROAD_TYPES.end();
}

void OSMParser::printStats()const {
    std::cout << "=== OSM Data Statistics ===" << std::endl;
    std::cout << "Total nodes: " << nodes_.size() << std::endl;
    std::cout << "Total ways: " << ways_.size() << std::endl;

    std::unordered_map<std::string, int> type_counts;
    for (const auto& way : ways_) {
        type_counts[way.highway_type]++;
    }

    std::cout << "\nWays by type:" << std::endl;
    for (const auto& [type, count] : type_counts) {
        std::cout << "  " << type << ": " << count << std::endl;
    }
}

graph::CSRGraph OSMParser::buildGraph() const {
    std::unordered_map<uint64_t, uint32_t> osm_to_internal;

    std::unordered_set<uint64_t> used_nodes;
    for (const auto& way : ways_) {
        for (uint64_t ref : way.node_refs) {
            used_nodes.insert(ref);
        }
    }

    std::vector<OSMNode> filtered_nodes;
    filtered_nodes.reserve(used_nodes.size());

    for (const auto& node : nodes_) {
        if (used_nodes.count(node.osm_id)) {
            osm_to_internal[node.osm_id] = static_cast<uint32_t>(filtered_nodes.size());
            filtered_nodes.push_back(node);
        }
    }

    std::vector<std::pair<uint32_t, uint32_t>> edges;
    std::vector<float> weights;

    for (const auto& way : ways_) {
        for (size_t i = 0; i + 1 < way.node_refs.size(); ++i) {
            auto it1 = osm_to_internal.find(way.node_refs[i]);
            auto it2 = osm_to_internal.find(way.node_refs[i + 1]);

            if (it1 == osm_to_internal.end() || it2 == osm_to_internal.end()) continue;

            uint32_t n1 = it1->second;
            uint32_t n2 = it2->second;

            const auto& node1 = filtered_nodes[n1];
            const auto& node2 = filtered_nodes[n2];

            double dist = haversineDistance(node1.lat, node1.lon, node2.lat, node2.lon);
            float weight = computeEdgeWeight(way, dist);

            edges.emplace_back(n1, n2);
            weights.push_back(weight);

            if (!way.one_way) {
                edges.emplace_back(n2, n1);
                weights.push_back(weight);
            }
        }
    }

    graph::CSRGraph graph;
    graph.buildFromEdgeList(static_cast<uint32_t>(filtered_nodes.size()), edges, weights);

    return graph;
}

double OSMParser::haversineDistance(double lat1, double lon1, double lat2, double lon2) const {
    double dLat = (lat2 - lat1) * PI / 180.0;
    double dLon = (lon2 - lon1) * PI / 180.0;

    lat1 = lat1 * PI / 180.0;
    lat2 = lat2 * PI / 180.0;

    double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
               std::sin(dLon / 2) * std::sin(dLon / 2) * std::cos(lat1) * std::cos(lat2);
    double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));

    return EARTH_RADIUS_KM * c;
}

float OSMParser::computeEdgeWeight(const OSMWay& way, double length) const {
    float speed = way.max_speed;

    if (speed <= 0) {
        auto it = DEFAULT_SPEEDS.find(way.highway_type);
        if (it != DEFAULT_SPEEDS.end()) {
            speed = it->second;
        }
        else {
            speed = 40.0f;
        }
    }

    float time_hours = (length / speed);
    return time_hours * 3600.0f;
}

}
}