#pragma once
#include <memory>
#include <unordered_map>
#include <limits.h>
#include <chrono>
#include <fstream>
#include <set>
#include "graph.hpp"
#include "label.hpp"
#include "utils.hpp"
#include "priority_queue.hpp"
#include "heuristic.hpp"

using Solutions = std::vector<Label>;

class NwrcaSolver {
/**
 * Implementation of the algorithm NWRCA* described in 
 * "A Fast and Simple Algorithm for the Resource Constrained 
 * Shortest Path Problem"
 * see: https://drops.dagstuhl.de/storage/00lipics/lipics-vol351-esa2025/LIPIcs.ESA.2025.97/LIPIcs.ESA.2025.97.pdf
 */
public:
    NwrcaSolver();
    
    NwrcaSolver(Graph &G, int s, int t);
    
    ~NwrcaSolver();

    /**
     * @param G a graph
     * @param s the source vertex
     * @param t the target vertex
     * 
     * @return a bucket priority queue initialized with the 
     * pre-computed heuristic and ``find_max_delta_cost`` function.
     */
    BucketPriorityQueue pre_computation(
        Graph &G,
        int s,
        int t
    );

    /**
     * @brief create a file to store the resulting path.
     * 
     * @param results a vector of path
     * @param filename name of the results file
     */
    void save_result(
        const std::vector<std::vector<int>> &results,
        const std::string &filename
    );

    /**
     * @brief main function, contains the search loop.
     * 
     * @param G a graph
     * @param s the source vertex
     * @param t the target vertex
     * @param cost_heuristics heuristic array that has been computed for the cost
     * @param  resource_heuristics heuristic array for all the other resources
     * @param Q the bucket priority queue
     * 
     * @return a set of non dominated label pointers
     */
    std::vector<LabelPtr> search(
        Graph &G,
        int s,
        int t,
        CostArray cost_heuristics,
        CostArray resource_heuristics,
        BucketPriorityQueue &Q
    );

private:
    bool _is_label_dominated(LabelPtr l, std::vector<LabelPtr> &label_collection);

    void _remove_dominated_labels(LabelPtr l, std::vector<LabelPtr> &label_collection);

    bool _lex_less(LabelPtr l1, LabelPtr l2);

    void _add_non_dominated_label(LabelPtr l, std::vector<LabelPtr> &label_collection);

    bool _prune_by_resource_consumption(LabelPtr l, const Arc &a, const int nb_disposable_resources, CostArray resource_heuristics);

    bool _check_resource_consumption();

    uint _nb_vertices;
    CostArray _heuristics;
    VertexIdArray _depth_op;
};