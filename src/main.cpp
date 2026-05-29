#include <iostream>
#include <fstream>
#include <string>
#include "utils.hpp"
#include "graph.hpp"
#include "graph_importer.hpp"
#include "heuristic.hpp"
#include "nwrca_solver.hpp"
#include "label_collection.hpp"
#include "irca_solver.hpp"


enum Solver { IRCA, NWRCA };

struct AllParameters {
    SolverParameters solver_params;
    Solver solver_used;
};


static bool parseInt(const char* s, int& out) {
    if (!s) {
        return false;
    }

    char* end = nullptr;
    long v = std::strtol(s, &end, 10);
    
    if (*s == '\0' || *end != '\0') {
        return false;
    } 
    
    out = static_cast<int>(v);
    return true;
}


static AllParameters parse_args(int argc, char** argv) {

    std::string instance_path;
    std::vector<int> resource_limits = {COST_MAX}; // the first resource is always the cost
    SolverParameters parameters{instance_path, false, false, false, -1, -1, resource_limits};

    Solver solver_used = IRCA;

    std::string opt = std::string();
    for (int i = 1; i < argc; ++i) {
        opt = std::string(argv[i]);

        if (opt == "--instance") {
            std::cout << argv[i+1] << std::endl;
            parameters.instance_path = argv[i+1];
        }

        if (opt == "--optim") parameters.activate_optim = true;
        if (opt == "--heuristic") parameters.activate_tree_heuristic = true;
        if (opt == "--logging") parameters.logging = true;
        if (opt == "--nwrca") solver_used = NWRCA;

        // classical RCSP //
        opt = std::string(argv[i]);

        if (opt == "--source") {
            if (i + 1 < argc && parseInt(argv[i + 1], parameters.source)) {
                ++i;
            } else {
                std::cerr << "[Warning] Ignoring invalid or missing value for --source\n";
            }
        }

        if (opt == "--target") {
            if (i + 1 < argc && parseInt(argv[i + 1], parameters.target)) {
                ++i;
            } else {
                std::cerr << "[Warning] Ignoring invalid or missing value for --source\n";
            }
        }

        else if (opt == "--rl") { // resource limits
            bool found = false;

            while (i + 1 < argc && argv[i + 1][0] != '-') {
                int v;

                if (parseInt(argv[i + 1], v)) {
                    parameters.resource_limits.push_back(v);
                    ++i;
                    found = true;
                } else {
                    std::cerr << "[Warning] Skipping invalid resource limit: "
                              << argv[i + 1] << "\n";
                    ++i;
                }
            }

            if (!found) {
                std::cerr << "[Warning] --rl provided but no valid values found\n";
            }
        }

    }

    return AllParameters {
        parameters,
        solver_used
    };
}


int main(int argc, char* argv[]) {
    auto start = std::chrono::high_resolution_clock::now();

    std::cout << "Resource Constrained Shortest Path Application" << std::endl;
    
    AllParameters all_params = parse_args(argc, argv);
    SolverParameters params = all_params.solver_params;
    Solver solver_used = all_params.solver_used;

    bool is_classical_rcsp = params.resource_limits.size() > 0 && params.source != -1 && params.target != -1;

    std::cout << "RCSP Solver" << std::endl;
    std::cout << "Parameters:" << std::endl;
    std::cout << "Logging: " << params.logging << std::endl;
    std::cout << "Optimization: " << params.activate_optim << std::endl;
    std::cout << "Tree Heuristic: " << params.activate_tree_heuristic << std::endl;

    if (is_classical_rcsp) {
        std::cout << "source: " << params.source << std::endl;
        std::cout << "target: " << params.target << std::endl;
        for (int u: params.resource_limits) {
            std::cout << "resource limit: " << u << std::endl;
        }
    }

    bool is_rcsp = params.instance_path.substr(params.instance_path.size() - 4) == "rcsp";
    bool is_xy = params.instance_path.substr(params.instance_path.size() - 2) == "xy";
    
    Graph rcsp_instance;

    if (is_rcsp) {
        if (is_classical_rcsp) {
            rcsp_instance = GraphImporter::load_from_rcsp_disposable_only(
                params.instance_path, 
                params.resource_limits, 
                params.source, 
                params.target);
        } else {
            rcsp_instance = GraphImporter::load_from_rcsp(params.instance_path);
        }
    } else if (is_xy) {
        rcsp_instance = GraphImporter::load_from_xy(
            params.instance_path, 
            params.resource_limits);
        rcsp_instance.set_source(params.source);
        rcsp_instance.set_target(params.target);
    } else {
        assert((is_rcsp || is_xy) && "The file format is not recognized");
    }

    std::cout << "Instance " << params.instance_path << " loaded." << std::endl; 

    const VertexId s = rcsp_instance.get_source();
    const VertexId t = rcsp_instance.get_target();
    const int nd_dim = rcsp_instance.get_resource_dim();
    const int d_dim = rcsp_instance.get_disposable_resource_dim();

    std::cout << "Solving an RCSP instance with " 
              << rcsp_instance.get_num_vert() << " vertices, " 
              << nd_dim << " non disposable resources, " 
              << d_dim << " disposable resources, with source=" 
              << s << " and target=" << t
              << std::endl;

    if (solver_used == IRCA) {
        std::cout << "Solve the instance with IRCA*" << std::endl;
        IrcaSolver(rcsp_instance, s, t, params);
    } else if (solver_used == NWRCA) {
        std::cout << "Solve the instance with NWRCA*" << std::endl;
        NwrcaSolver(rcsp_instance, s, t);
    }

    auto total_time = std::chrono::high_resolution_clock::now() - start;
    std::cout << "Total time: " << std::chrono::duration<double>(total_time).count() << std::endl;


    return 0;
}