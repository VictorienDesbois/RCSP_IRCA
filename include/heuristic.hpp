#pragma once
#include <queue>
#include <tuple>
#include "graph.hpp"
#include "label.hpp"
#include "priority_queue.hpp"

/**
 * @brief BFS
 */
void get_reachable_vertices(
    Graph &G, 
    VertexId source, 
    VertexIdArray depth_op
);


/**
 * @brief find the max cost difference. Necessary for the cyclic bucket queue
 * initialization. Use the admissibility property of the heuristic to compute
 * the ``delta_f`` for edge ``uv``:
 * ``delta_f = h(u) + cost(uv) - h(v)``
 * knowing that ``h(v) <= (hu) + cost(uv)``.
 * To find the minmal delta_f, iterate through all edges of ``G``.
 * 
 * @param G a graph
 * @param heuristics the array of pre-computed lower bounds for all disposable resources
 * @param cost_idx the disposable resource corresponding to the cost (usually 0)
 * 
 * @return the minimal ``delta_f``
 */
Cost find_max_delta_cost(
    Graph &G, 
    CostArray heuristics, 
    uint cost_idx
);


/**
 * Dijkstra's Algorithm with re-expansion allowed
 */

 /**
  * @brief run Dijkstra's algorithm with re-expansion to fill the dist array 
  * for a given disposable resource.
  */
bool Dijkstra_disposable(
    Graph &G, 
    HeapPriorityQueue &Q,
    CostArray heuristics,
    VertexIdArray depth_op,
    VertexIdArray parent,
    uint cost_idx,
    VertexId source
);


/**
 * @brief run Dijkstra's algorithm with re-expansion to fill the dist array 
 * for a given vertex corresponding to the tail of a mandatory edge. 
 * The cost of the graph is defined to be the "cost resource". 
 */
bool Dijkstra_mandatory_edges(
    Graph &G, 
    HeapPriorityQueue &Q,
    CostArray dist_array,
    VertexIdArray depth_op,
    VertexIdArray parent,
    uint mandatory_edge_tail,
    VertexId source
);


/**
 * @brief compute a lower bound from source to all other vertices 
 * of a graph ``G`` for a given disposable resource.
 * Exponential time in worst case.
 * 
 * @param G a graph
 * @param Q priority queue
 * @param dist_array store minimal distances from source to all vertices
 * @param parent map corresponding to children -> parent for all vertices
 * @param dist_array_id the resource for which the distance
 * @param resource_idx the resource corresponding to the cost
 * @param source the vertex starting the computation
 * @param max_depth the number of time a node can be revisited
 * 
 * @return true if there is no negative cycle.
 */
bool Dijkstra_non_elementary(
    Graph &G, 
    HeapPriorityQueue &Q,
    CostArray dist_array,
    VertexIdArray depth_op,
    VertexIdArray parent,
    uint dist_array_id,
    uint resource_idx,
    VertexId source,
    uint max_depth
);


/**
 * @brief Exponential time algorithm to compute the true minimal distance from a 
 * vertex source to a vertex target for a given disposable resource. (used when Dijkstra
 * finds negative cycle)
 * 
 * @param G the graph
 * @param source source vertex
 * @param target target vertex
 * @param disp_resource_id the id of the disposable resource
 * 
 * @return the cost in the given disposable resource of the path from source to target  
 */

Cost search_dist_disposable_resource(
    Graph &G,
    VertexId source,
    VertexId target,
    size_t disp_resource_id
);



/**
 * Kruskal
 */

struct Item {
    Cost rank;
    VertexId vertex;
};

struct Compare {
    bool operator()(const Item& a, const Item& b) const {
        return a.rank > b.rank; // smaller rank first
    }
};

/**
 * @brief time complexity: O(|E| x log(|V|))
 * 
 * @param edges the graph as a vector of edges.
 * 
 * @return the minimum spanning tree cost
 */
int Kruskal(int V, std::vector<std::vector<int>> &edges);