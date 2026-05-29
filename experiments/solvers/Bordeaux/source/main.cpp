#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <climits>
#include "rcsp_interface.hpp"
#include "rcsp_data.hpp"
#include "rcsp_parameters.hpp"

using namespace bcp_rcsp;

bool parseRCSPFile(const std::string& filename, GraphData& graph) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    std::string line, token;
    int nb_vertices = 0;
    int total_file_resources = 0;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::stringstream ss(line);
        if (!(ss >> token)) continue;

        if (token == "nb_vertices") {
            ss >> nb_vertices;
        } 
        else if (token == "source") {
            ss >> graph.sourceVertexId;
        } 
        else if (token == "target") {
            ss >> graph.sinkVertexId;
        } 
        else if (token == "Resources") {
            std::string resType;
            while (ss >> resType) {
                total_file_resources++;
                if (total_file_resources > 1) {
                    ResourceData rd(graph.resources.size()); 
                    if (resType == "d") {
                        rd.type = ResourceData::Main;
                        if (graph.resources.size() > 0) rd.type = ResourceData::SecondaryDisposable;
                        rd.step = 1.0;
                    } else {
                        rd.type = ResourceData::SecondaryNonDisposable;
                    }
                    graph.resources.push_back(rd);
                }
            }

            int nb_lib_resources = graph.resources.size();
            for (int i = 0; i < nb_vertices; ++i) {
                VertexData v(i);
                for (int r = 0; r < nb_lib_resources; ++r) {
                    v.accumResConsumptionLB[r] = (i == graph.sourceVertexId) ? 0.0 : -RCSP_INFINITY;
                    v.accumResConsumptionUB[r] = (i == graph.sourceVertexId) ? 0.0 : RCSP_INFINITY;
                }
                graph.vertices.push_back(v);
            }
        } 
        else if (token == "e") {
            int u, v;
            char sep;
            if (!(ss >> u >> v >> sep)) continue;

            ArcData arc(graph.arcs.size());
            arc.tailVertexId = u;
            arc.headVertexId = v;

            for (int i = 0; i < total_file_resources; ++i) {
                double val, lb, ub;
                ss >> val >> lb >> ub >> sep;

                if (i == 0) {
                    arc.pureCost = val;
                } else {
                    int libIdx = i - 1;

                    if (0 <= val && val <= 10000) {} else { val = 5; }
                    if (0 <= lb && ub <= 10000) {} else { ub = 10000; }
                    if (0 <= lb && ub <= 10000) {} else { lb = 0; }

                    arc.resConsumption[libIdx] = val;
                    arc.accumResConsumptionLB[libIdx] = lb;
                    arc.accumResConsumptionUB[libIdx] = ub;
                }
            }
            graph.arcs.push_back(arc);
        }
    }
    return true;
}

int main(int argc, char** argv) {
    std::string filename = (argc > 1) ? argv[1] : "../../../../instances/general_rcsp/RENNES/RENNES_2d_0nd_0.rcsp";
    GraphData graph(0, 0, 0, 0);

    std::cout << "start parsing file" << std::endl;
    if (!parseRCSPFile(filename, graph)) {
        std::cout << "error while parsing" << std::endl;
        return 1;
    }

    for (size_t i = 0; i < graph.resources.size(); ++i) {
        graph.resources[i].step = 1.0; 
    }
    std::cout << "graph generated" << std::endl;

    if (!graph.generatePreprocessedInfo()) return 1;

    SolverParameters params;
    params.maxNumOfEnumeratedSolutions = 0;
    params.maxNumOfLabelsInEnumeration = 0;
    
    params.maxNumOfLabelsInHeurEnumeration = 1000000; 

    std::cout << "label limit init" << std::endl;


    Data solverData(graph, params);
    // solverData.colGenPhasesConfig.emplace_back(false, true, 50); 
    // solverData.colGenPhasesConfig.emplace_back(false, true, 500);
    solverData.colGenPhasesConfig.emplace_back(true, true, 2000);

    std::cout << "solver setup" << std::endl;

    SolverInterface* solver = createAndPrepareSolver(solverData);
    std::cout << "take the graph in input:" << std::endl;
    SolverInput input(graph.arcs.size());
    SolverOutput output;

    std::cout << "start solver" << std::endl;

    try {
        if (solver->runPricing(input, output) && !output.solPts.empty()) {
            std::cout << "Path found! Cost: " << output.bestSolutionCost << std::endl;
        } else {
            std::cout << "No path found within limits." << std::endl;
        }
    } catch (const std::bad_alloc& e) {
        std::cerr << "Memory exhausted. Your resources are too 'loose'." << std::endl;
    }

    std::cout << "end solver" << std::endl;

    delete solver;
    return 0;
}