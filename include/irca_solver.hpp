#pragma once
#include <memory>
#include <limits.h>
#include <chrono>
#include <fstream>
#include <set>
#include <map>
#include <bits/stdc++.h>
#include <algorithm>
#include <vector>
#include <unordered_map>
#include "graph.hpp"
#include "label.hpp"
#include "utils.hpp"
#include "priority_queue.hpp"
#include "heuristic.hpp"
#include "label_collection.hpp"


using Solutions = std::vector<Label>;

enum HeuristicType { SIMPLE, TREE };

struct SolverParameters {
    std::string instance_path;

    bool activate_tree_heuristic;
    bool activate_optim;
    bool logging;

    int source;
    int target;
    std::vector<int> resource_limits;
};

struct MandatoryEdgesData {
    std::vector<bool> mandatory_edges_visited;
    bool need_to_compute_span_tree;
};

struct HeuristicData {
    std::vector<bool> mandatory_edges_visited;
    int min_span_tree;
};

struct HGraphData {
    std::vector<std::vector<int>> H_vertices;
    size_t H_nb_vertices;
    int min_dist_to_tree;
    int min_dist_to_target;
};



class IrcaSolver {
public:
    
    IrcaSolver(
        Graph &G,
        VertexId s,
        VertexId t,
        SolverParameters params
    );
    
    ~IrcaSolver();

    /**
     * @brief main algorithm: search through the state space guided by an heuristic and prune
     * dominated or illegal labels (i.e. that does not respect resource constraints).
     * 
     * @param G the graph of the instance
     * @param s the source vertex in G
     * @param t the target vertex in G
     * 
     * @return a path from s to t respecting resource constraints 
     */
    Path search(
        Graph &G,
        VertexId s,
        VertexId t,
        BucketPriorityQueue &Q
    );

private:
    /**
     * @brief compute lower bounds for each disposable resources and
     * initialize the tree heuristic lower bounds for each mandatory edges 
     * (use Dijkstra's algorithm with re-expansion).
     * Check if some disposable resource graph have negative cycle.
     * Thanks to the computed distances, initialize the priority queue and return it.
     * 
     * @param G the graph of the instance
     * @param s the source vertex in G
     * @param t the target vertex in G
     * 
     * @return the priority queue of IRCA*
     */
    BucketPriorityQueue _pre_computation(
        Graph &G,
        int s,
        int t
    );

    /**
     * @brief get the shortest distance between a source vertex and a target vertex
     * for a specific disposable resource.
     * 
     * @param G the graph of the instance
     * @param source a vertex in G
     * @param target a vertex in G
     * @param disp_resource_id the id of the disposable resource
     * @return a lower bound of a shortest path for the disposable resource from source to target.
     */
    Cost _get_dist_disposable_resource(
        Graph &G,
        VertexId source,
        VertexId target,
        size_t disp_resource_id
    );

    /**
     * @param l a label pointer
     * @param a the current edge visited
     * @param nb_disposable_resources
     * 
     * @return true if taking the edge ``a`` from label ``l`` is illegal in term
     * of resource consumption.
     */
    bool _prune_by_resource_consumption(
        LabelPtr l, 
        const Arc &a, 
        const int nb_disposable_resources 
    );

    // utils

    /**
     * @param l a label pointer
     * 
     * @return the path given by the label
     */
    Path _get_path(LabelPtr l);

    /**
     * @param p a path
     */
    void _print_path(Path &p);

    // pre-computation

    /**
     * @brief 
     * 
     * @param G the graph
     * @param rev_G the reverse graph given by ``G``
     * @param t the target vertex of the instance
     * @param s the source vertex of the instance
     */
    void _compute_disposable_resource_lower_bounds(Graph &G, Graph &rev_G, int t, int s);

    /**
     * @brief 
     * 
     * @param G the graph
     * @param rev_G the reverse graph given by ``G``
     */
    void _find_mandatory_edges(Graph &G, Graph &rev_G, int t);

    /**
     * @brief
     * 
     * @param rev_G the reverse graph given by ``G``
     */
    void _compute_mandatory_edges_lower_bounds(Graph &rev_G);

    // heuristics helpers

    /**
     * @param visited_edges
     * @param succ_vertex
     * 
     * @return the complete graph between mandatory edges H
     */
    HGraphData _construct_H_vertices(std::vector<bool> &visited_edges, int succ_vertex);

    /**
     * @param H_vertices vector containing the mandatory edges data, necessary
     * to construct the vertices of graph H
     * @param nb_H_vertices the number of mandatory edges included in H
     * 
     * @return the minimum spanning tree cost of the mandatory "edges" graph.
     */
    int _get_min_span_tree_cost(std::vector<std::vector<int>> &H_vertices, size_t nb_H_vertices);


    /**
     * @param parent the previous label
     * @param succ the edge successor to the vertex of the current label
     * 
     * @return ``lb(parent_vertex, tree) + min_span_tree + lb(tree, target)`` 
     * (with lb meaning lower bound)
     */
    int _compute_tree_heuristic(LabelPtr parent, const Arc &succ);

    /**
     * @param v a vertex
     * 
     * @return the lower bound ``lb(v,target)``
     */
    int _compute_simple_heuristic(VertexId v);

    /**
     * @param parent the previous label
     * @param succ the edge successor to the vertex of the current label
     * 
     * @return the list of visited mandatory edges and a boolean to know 
     * if min span tree need to be recomputed
     */
    MandatoryEdgesData _get_heuristic_data(LabelPtr parent, const Arc &succ);

    /**
     * @param parent the previous label
     * @param succ the edge successor to the vertex of the current label
     * 
     * @return the heuristic from edge succ coming from parent to the target vertex
     */
    int _get_h(LabelPtr parent, const Arc &succ);
    
    int _compute_label_heuristic(
        LabelPtr l, // parent label
        int succ_vertex,
        std::vector<bool> visited_edges,
        bool compute_min_span_tree_cost
    );

    // graph related data
    Graph &_G;
    VertexId _instance_source;
    VertexId _instance_target;
    uint _nb_vertices;

    // Heuristic
    HeuristicType _heuristic_type;
    
    //  disposable lower bound and heuristic
    CostArray _disposable_resource_lower_bounds;
    std::vector<bool> _disp_res_with_negative_cycle;
    VertexIdArray _depth_op;
    std::vector<int> disposable_target_upper_bound;
    bool _impossible_instance;
    bool _disposable_heuristic_only;

    //  non disposable heuristic
    std::vector<Arc> _mandatory_edges;
    CostArray _mandatory_cost_lower_bounds;
    std::map<VertexId, int> _mandatory_vert_to_dist_id;
    std::map<LabelPtr, HeuristicData> _label_to_nd_heuristic_data;
    std::vector<bool> _current_visited_mandatory_edges;
    int _current_min_span_tree_cost;

    // utils
    bool _logging;
    SolverParameters _parameters;
    int _total_cost;

};