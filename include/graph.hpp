#pragma once
#include <vector>
#include <string>
#include <iostream>
#include <cassert>
#include <optional>
#include <algorithm>
#include <sstream>
#include <unordered_map>
#include "utils.hpp"


using ResourceList = std::vector<Cost>;

struct ResourceList_hash {
    std::size_t operator()(const ResourceList& l) const {
        std::size_t seed = 0;
        for (int i : l) {
            seed ^= std::hash<int>()(i) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        }
        return seed;
    }
};

struct ResourceVec {
    ResourceList r;
    ResourceList l;
    ResourceList u;
    
    bool in_interval(ResourceList &accumulation) const {
        return vec_less_or_equal(l, accumulation) && vec_less_or_equal(accumulation, u);
    };
};

class Arc {
public:
    Arc() {};

    Arc(
        VertexId from,
        VertexId to,
        uint id,
        ResourceVec res,
        ResourceVec disposable_res,
        std::vector<int> cost_idx,
        std::vector<int> disposable_cost_idx
    );

    /**
     * getters
     */
    VertexId get_from() const;
    VertexId get_to() const;
    uint get_id() const;
    const std::vector<int>& get_costs() const;
    int get_cost(uint cost_id);
    const ResourceVec& get_resource() const;
    const ResourceVec& get_disposable_resource() const;

    bool operator==(const Arc &other) {
        return _from == other.get_from() && 
               _to == other.get_to()     &&
               _id == other.get_id(); 
    }

private:
    VertexId _to;
    VertexId _from;
    uint _id;
    
    std::vector<int> _costs; // TODO: multi-objectives  
    ResourceVec _res;
    ResourceVec _disposable_res;
};


using ArcId = int;
using Path = std::vector<std::pair<ArcId,VertexId>>;

struct pair_hash {
    std::size_t operator()(const std::pair<int, int>& p) const {
        return std::hash<int>()(p.first) ^ (std::hash<int>()(p.second) << 1);
    }
};

class Graph {
public:
    Graph();
    
    Graph(int n, int dims, int disposable_dim, std::vector<int> cost_idx, std::vector<int> disposable_cost_idx);
    
    /**
     * setters
     */
    void set_target(int target);
    void set_source(int source);

    /**
     * getters
     */
    VertexId get_source() const;
    VertexId get_target() const;
    VertexId get_num_vert() const;
    int get_resource_dim() const;
    int get_disposable_resource_dim() const;
    int get_cost_dim() const;

    /**
     * @brief manage multi-graphs, return a list of edges corresponding to
     * u and v vertices
     * 
     * @param u tail
     * @param v head
     * @return the list of edges corresponding to the uv vertices
     */
    std::vector<Arc> get_arc(VertexId u, VertexId v);

    /**
     * @param v a vertex
     * @return the successors of v
     */
    const std::vector<Arc>& get_successors(VertexId v) const;
    
    /**
     * @brief add an edge in the arc
     * 
     * @param u tail
     * @param v head
     * @param res non disposable resource vector 
     * @param disposable_res disposable resource vector
     */
    void add_arc(int u, int v, ResourceVec res, ResourceVec disposable_res);
    
    /**
     * @return the adjacency list
     */
    const std::vector<std::vector<Arc>>& get_adj_list() const;

    /**
     * @return true if the path respects the resource constraints at each step
     */
    bool path_checker(Path &p);

    /**
     * @return the graph where the head an tails have been reversed
     */
    Graph get_reverse();

    /**
     * @return string format of the adjacency list
     */
    std::string adj_list_to_str();


private:
    int _n;
    int _dim;
    int _disposable_dim;
    std::vector<int> _cost_idx;
    std::vector<int> _disposable_cost_idx;
    std::vector<std::vector<Arc>> adj;

    int _src;
    int _tgt;

    std::unordered_map<std::pair<int,int>, int, pair_hash> arc_count;

    void extend_adj_list(size_t max_element);
};

