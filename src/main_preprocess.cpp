#include"parser/osm_parser.h"
#include<iostream>
#include<chrono>

void printUsage(const char* prog) {
    std::cout << "Usage: " << prog << " <input.osm> <output.graph>\n";
    std::cout << "\n";
    std::cout << "Parses OSM data, builds graph, runs CH preprocessing,\n";
    std::cout << "and saves the processed graph to binary format.\n";
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_file = argv[2];

    std::cout << "=== FastRouteEngine Preprocessor ===" << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    std::cout << "\n[1/4] Parsing OSM data..." << std::endl;
    fast_route_engine::parser::OSMParser parser;
    if (!parser.parseXML(input_file)) {
        std::cerr << "Failed to parse OSM file: " << input_file << std::endl;
        return 1;
    }
    parser.printStats();

    auto parse_time = std::chrono::high_resolution_clock::now();
    auto parse_ms = std::chrono::duration_cast<std::chrono::milliseconds>(parse_time - start).count();
    std::cout << "  Completed in " << parse_ms << " ms" << std::endl;

    std::cout << "\n[2/4] Building CSR graph..." << std::endl;
    auto graph = parser.buildGraph();
    std::cout << "  Nodes: " << graph.nodeCount() << std::endl;
    std::cout << "  Edges: " << graph.edgeCount() << std::endl;

    auto build_time = std::chrono::high_resolution_clock::now();
    auto build_ms = std::chrono::duration_cast<std::chrono::milliseconds>(build_time - parse_time).count();
    std::cout << "  Completed in " << build_ms << " ms" << std::endl;

	return 0;
}