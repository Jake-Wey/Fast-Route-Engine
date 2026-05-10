#include"graph/csr_graph.h"
#include"server/http_server.h"
#include<iostream>
#include<csignal>

std::unique_ptr<fast_route_engine::server::HTTPServer> server;

void printUsage(const char* prog) {
    std::cout << "Usage: " << prog << " <graph.bin> [port]\n";
    std::cout << "\n";
    std::cout << "Starts the FastRouteEngine query server.\n";
    std::cout << "  graph.bin  - Preprocessed graph file (from fastroute-preprocess)\n";
    std::cout << "  port       - Server port (default: 8080)\n";
}

void signalHandler(int signum) {
    std::cout << "\nShutting down server..." << std::endl;
    if (server) {
        server->stop();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
	if (argc < 2) {
        printUsage(argv[0]);
        return 1;
	}

    std::string graph_file = argv[1];
    int port = (argc > 2) ? std::atoi(argv[2]) : 8080;

    std::cout << "=== FastRouteEngine Query Server ===" << std::endl;

    std::cout << "Loading graph from: " << graph_file << std::endl;
    auto graph = fast_route_engine::graph::CSRGraph::loadFromBinary(graph_file);

    if (graph.nodeCount() == 0) {
        std::cerr << "Failed to load graph or graph is empty" << std::endl;
        return 1;
    }

    std::cout << "Loaded graph with " << graph.nodeCount() << " nodes and "
              << graph.edgeCount() << " edges" << std::endl;

    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    server = std::make_unique<fast_route_engine::server::HTTPServer>(port, graph);
    server->start();

    return 0;
}