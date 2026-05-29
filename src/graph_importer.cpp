#include "graph_importer.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cassert>




Graph GraphImporter::create_rcsp_graph(const std::string &filename, std::vector<int> &resource_upper_bounds, int s, int t) {
    
    bool is_classical_rcsp = resource_upper_bounds.size() != 0 && s != -1 && t != -1;

    std::ifstream in(filename);

    if (!in) {
        std::cerr << "Cannot open file: " << filename << std::endl;
        std::abort();
    }

    int nb_vertices = -1;
    int source = -1;
    int target = -1;
    int nb_non_disp = 0;
    size_t nb_disp = 0;

    std::string line;
    std::vector<std::string> resource_identifiers;

    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::stringstream str_stream(line);
        std::string tag;
        str_stream >> tag;

        if (tag == "nb_vertices") {
            str_stream >> nb_vertices;
        }

        if (tag == "source") {
            str_stream >> source;
        }
        
        if (tag == "target") {
            str_stream >> target;
        }
        
        if (tag == "Resources" && !is_classical_rcsp) {
            std::string resource_identifier;
            while (str_stream >> resource_identifier) {
                resource_identifiers.push_back(resource_identifier);
                if (resource_identifier == "d") nb_disp++;
                else if (resource_identifier == "nd") nb_non_disp++;
            }
        } else {
            std::string resource_identifier;
            while (str_stream >> resource_identifier) {
                if (resource_identifier == "d" && nb_disp < resource_upper_bounds.size()) {
                    nb_disp++;
                    resource_identifiers.push_back(resource_identifier);
                }
            }
            nb_non_disp = 0;
        }
        
        if (resource_identifiers.size() > 0) {
            break;
        }
    }

    Graph g = Graph(nb_vertices, nb_non_disp, nb_disp, {}, {0});
    g.set_source(source);
    g.set_target(target);

    while (std::getline(in, line)) {

        std::stringstream str_stream(line);
        std::string tag;
        str_stream >> tag;

        if (tag == "e") {
            int u, v;
            char delimiter;
            str_stream >> u >> v >> delimiter;

            ResourceVec non_disposable;
            ResourceVec disposable;

            int i = 0;
            for (std::string id: resource_identifiers) {
                int r, low, up;
                str_stream >> r >> low >> up >> delimiter;
                
                if (!is_classical_rcsp) { // normal RCSP
                    if (id == "d") {
                        // disposable.r.push_back(std::max(0,r));
                        disposable.r.push_back(r);
                        disposable.l.push_back(low);
                        disposable.u.push_back(up);
                    } else if (id == "nd") {
                        non_disposable.r.push_back(r);
                        non_disposable.l.push_back(low);
                        non_disposable.u.push_back(up);  
                    }
                } else { // Upper bound only
                    if (id == "d" && i < static_cast<int>(resource_upper_bounds.size())) {
                        disposable.r.push_back(std::max(0,r));
                        disposable.l.push_back(INT_MIN);
                        disposable.u.push_back(resource_upper_bounds[i]);
                        i++;
                    }
                }
            }

            if (!is_classical_rcsp) {
                assert(disposable.r.size() + non_disposable.r.size() == resource_identifiers.size() && "the number of resource is not respected.");
                g.add_arc(u, v, non_disposable, disposable);
            } else {
                if (u == nb_vertices-2) { // replace the original source edge with the source indicated in parameter
                    g.add_arc(u, s, non_disposable, disposable);
                } else if (v == nb_vertices-1) { // do the same for target edge
                    g.add_arc(t, v, non_disposable, disposable);
                } else {
                    g.add_arc(u, v, non_disposable, disposable);
                }
            }
        }    
    }

    return g;
}


/**
 * Load for an RCSP file, all data is specified inside it (source, target and resource bounds for each edges)
 */
Graph GraphImporter::load_from_rcsp(const std::string &filename) {
    std::vector<int> empty_resource_bounds;
    Graph g = create_rcsp_graph(filename, empty_resource_bounds, -1, -1);
    return g;
}


/**
 * Load the graph from a RCSP file, but all data are override with the upper bound for disposable resources chosen by the user as well as the source and the target
 */
Graph GraphImporter::load_from_rcsp_disposable_only(const std::string &filename, std::vector<int> &resource_upper_bounds, int source, int target) {
    Graph g = create_rcsp_graph(filename, resource_upper_bounds, source, target);
    return g;
}


/**
 * Take in input the upper bounds, not available in the file.
 */
Graph GraphImporter::load_from_xy(const std::string &filename, std::vector<int> resource_upper_bounds) {
    std::ifstream in(filename);
    if (!in) {
        std::cerr << "Cannot open file: " << filename << std::endl;
        std::abort();
    }

    int num_nodes = -1;
    int num_edges = -1;

    std::string line;

    // ----------------------------------------------------
    // Parse header
    // ----------------------------------------------------
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#')
            continue;

        std::stringstream ss(line);
        std::string tag;
        ss >> tag;

        if (tag == "nodes") {
            ss >> num_nodes;
            std::string tmp;
            ss >> tmp >> num_edges; // "edges X"
            break;
        }
    }

    assert(num_nodes > 0);
    assert(num_edges >= 0);

    // ----------------------------------------------------
    // Resource configuration
    // ----------------------------------------------------
    constexpr int STD_DIM = 0;        // 
    constexpr int DISP_DIM = 4;       // energy, elev_penalty, rand1, rand2

    // cost indices
    std::vector<int> cost_idx = {};
    std::vector<int> disp_cost_idx = {0};

    Graph g(
        num_nodes,
        STD_DIM,
        DISP_DIM,
        cost_idx,
        disp_cost_idx
    );

    // ----------------------------------------------------
    // Parse nodes + edges
    // ----------------------------------------------------
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#')
            continue;

        std::stringstream ss(line);
        std::string tag;
        ss >> tag;

        // ------------------ node ------------------
        if (tag == "v") {
            int id;
            int x, y, elevation;
            ss >> id >> x >> y >> elevation;
            continue;
        }

        // ------------------ edge ------------------
        if (tag == "e") {
            int u, v;
            int energy, elev_penalty, r1, r2;
            ss >> u >> v >> energy >> elev_penalty >> r1 >> r2;

            // ---------- non disposable resources ----------
            ResourceVec res;
            // res.r = {0};
            // if (v == 1200) {
            //     res.r = {1};
            // }

            // res.l = {0};
            // if (v == 12000) {
            //     res.l = {1};
            // }

            // res.u = {1};

            // ---------- disposable resource (energy) ----------
            ResourceVec disp;
            disp.r = {std::max(0, energy), std::max(0, elev_penalty), std::max(0, r1), std::max(0, r2)};
            // disp.r = {energy, elev_penalty, r1, r2};
            disp.l = {COST_MIN, COST_MIN, COST_MIN, COST_MIN};
            // disp.u = {COST_MAX,  300000,  300000,  300000};
            assert(resource_upper_bounds.size() == DISP_DIM && "The resource upper bound vector is greater than disposable resources.");
            disp.u = resource_upper_bounds;

            // disp.r = {r2};
            // disp.l = {COST_MIN};
            // disp.u = {COST_MAX};

            g.add_arc(u, v, res, disp);
        }
    }

    return g;
}
