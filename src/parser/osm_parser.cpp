#include"parser/osm_parser.h"
#include<iostream>
#include<fstream>

namespace fast_route_engine {
namespace parser {
namespace {
    const std::vector<std::string> ROAD_TYPES = {
        "motorway", "motorway_link",
        "trunk", "trunk_link",
        "primary", "primary_link",
        "secondary", "secondary_link",
        "tertiary", "tertiary_link",
        "residential", "living_street",
        "service", "unclassified"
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

}
}