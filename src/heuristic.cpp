#include <queue>
#include "heuristic.hpp"


const uint MAX_REOPENING = 10000000;

void get_reachable_vertices(
    Graph &G, 
    VertexId source, 
    VertexIdArray depth_op
) {
    std::queue<VertexId> Q;
    const auto adj = G.get_adj_list();
    depth_op[source] = 0;
    Q.push(source);

    VertexId max_v = source;
    uint max_depth_op = 0;

    while (!Q.empty()) {
        // do a breadth first search to fill the depth_op array
        VertexId v = Q.front();
        Q.pop();

        for (Arc a: adj[v]) {
            VertexId to = a.get_to();

            if (depth_op[to] == MAX_STATE_ID) {
                depth_op[to] = depth_op[v] + 1;
                if (max_depth_op < depth_op[to]) {
                    max_depth_op = depth_op[to];
                    max_v = to;
                } 
                Q.push(to);
            }
        }
    }

    std::cout << "max_depth: " << max_depth_op << std::endl;
    std::cout << "vertex: " << max_v << std::endl;
}


// inspired by https://bitbucket.org/s-ahmadi/multiobj/src/main/src/search/core_algs.h from Saman Ahmadi

bool Dijkstra_disposable(
    Graph &G, 
    HeapPriorityQueue &Q,
    CostArray heuristics,
    VertexIdArray depth_op,
    VertexIdArray parent,
    uint cost_idx,
    VertexId source
) {
    const size_t nb_vertex = G.get_num_vert();
    return Dijkstra_non_elementary(
        G, 
        Q,
        heuristics,
        depth_op,
        parent,
        cost_idx,
        cost_idx,
        source,
        nb_vertex
    );
}


bool Dijkstra_mandatory_edges(
    Graph &G, 
    HeapPriorityQueue &Q,
    CostArray dist_array,
    VertexIdArray depth_op,
    VertexIdArray parent,
    uint mandatory_edge_tail,
    VertexId source
) {
    // select the first disposable resource: the cost
    const int resource_id = 0;
    const size_t nb_vertex = G.get_num_vert();
    return Dijkstra_non_elementary(
        G, 
        Q,
        dist_array,
        depth_op,
        parent,
        mandatory_edge_tail,
        resource_id,
        source,
        nb_vertex
    );
}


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
) {
    const size_t nb_vertex = G.get_num_vert();
    const auto adj = G.get_adj_list();

    VertexIdArray depth = new VertexId[nb_vertex]();

    Q.clear();
    Q.set_cost_index(dist_array_id);
    Q.set_cost_array(dist_array);
    dist_array[source][dist_array_id] = 0;
    depth[source] = 0;

    if (parent != NULL) {
        parent[source] = MAX_STATE_ID;
    }

    Q.push(source);

    while(Q.size() > 0) {
        VertexId v = Q.pop();
        
        if (depth[v] + depth_op[v] >= max_depth) {
            assert(depth_op[v] != MAX_STATE_ID && "unreachable vertex");
            // Bellman-Ford invariant: depth >= nb_vertex (a simple path cannot contain more than nb_vertex we return false if it is the cases).
            return true;
        }

        for (Arc a: adj[v]) {
            VertexId tail = a.get_to(); 

            if (depth_op[a.get_to()] == MAX_STATE_ID) {
                continue;
            }

            // we can only use Dijkstra to find a lower bound on disposable resources.
            Cost gl_tail = dist_array[v][dist_array_id] + a.get_disposable_resource().r[resource_idx];

            if (gl_tail < dist_array[tail][dist_array_id]) {
                dist_array[tail][dist_array_id] = gl_tail; // heuristic corresponds to the previous heuristic + the cost of the current arc
                depth[tail] = depth[v] + 1;

                if (parent != NULL) {
                    parent[tail] = v;
                }

                // the tail is potentially revisited
                if (Q.contains(tail)) {
                    Q.decrease_key(tail);
                } else {
                    Q.push(tail);
                }
            }
        }
    }

    delete [] depth;
    return false; 
}




/**
 * For Bucket queue initialization
 */

Cost find_max_delta_cost(Graph &G, CostArray heuristics, uint cost_idx) {
    const uint nb_vertices = G.get_num_vert();
    const auto adj_list = G.get_adj_list();

    Cost max_delta_cost = 0;
    
    for (uint u = 0; u < nb_vertices; u++) {
        for (Arc a: adj_list[u]) {
            VertexId v = a.get_to();
            if (heuristics[v][cost_idx] == COST_MAX) {
                continue;
            }

            Cost delta_f = (heuristics[v][cost_idx] + a.get_costs()[cost_idx]) - heuristics[u][cost_idx];

            if (delta_f > max_delta_cost) {
                max_delta_cost = delta_f;
            }
        }
    }

    return max_delta_cost;
}



/**
 * Search algorithm for a single disposable resources in case where Dijkstra find a negative cycle.
 */


Cost search_dist_disposable_resource(
    Graph &G,
    VertexId source,
    VertexId target,
    size_t disp_resource_id
) {
    // TODO: how to use the dist computed by Dijkstra as heuristic to speed up the search?
    std::vector<Cost> dist(G.get_num_vert(), COST_MAX);
    std::priority_queue<Item, std::vector<Item>, Compare> Q;

    dist[source] = 0;
    Item current = Item({0,source});
    Q.push(current);

    while (!Q.empty()) {
        current = Q.top();
        Q.pop();
        VertexId head = current.vertex;

        for (const Arc &succ: G.get_successors(current.vertex)) {
            VertexId tail = succ.get_to();
            Cost resource_weight = succ.get_disposable_resource().r[disp_resource_id]; 
            Cost lower_bound = succ.get_disposable_resource().l[disp_resource_id]; 
            Cost upper_bound = succ.get_disposable_resource().u[disp_resource_id]; 
            Cost new_cost = std::max(lower_bound, dist[head] + resource_weight);

            // prune if the cost is greater than the upper bound
            if (new_cost > upper_bound) {
                continue;
            }

            // else if new cost is lower than the previous distance
            // add it to the priority queue
            if (new_cost < dist[tail]) {
                dist[tail] = new_cost;
                Q.push(Item{dist[tail], tail});
            }
        }
    }

    return dist[target];
}


/**
 * Kruskal implementation
 */


struct DisjointSet {
    std::vector<int> parent;
    std::vector<int> rank;
};

DisjointSet init_ds(int n) {
    std::vector<int> parent(n);
    std::vector<int> rank(n, 1);
    for (int i = 0; i < n; i++) {
        parent[i] = i;
    }
    return DisjointSet { parent, rank };
}

int find(DisjointSet &ds, int i) {
    if (ds.parent[i] != i) {
        ds.parent[i] = find(ds, ds.parent[i]);
    }
    return ds.parent[i];
}

void merge(DisjointSet &ds, int x, int y) {
    int s1 = find(ds, x);
    int s2 = find(ds, y);

    if (s1 != s2) {
        if (ds.rank[s1] < ds.rank[s2]) ds.parent[s1] = s2;
        else if (ds.rank[s1] > ds.rank[s2]) ds.parent[s2] = s1;
        else { 
            ds.parent[s2] = s1;
            ds.rank[s1]++;
        }
    }
}

bool comparator(std::vector<int> &a, std::vector<int> &b){
   return a[2] < b[2]; 
}

int Kruskal(int nb_vertices, std::vector<std::vector<int>> &edges) {
    
    sort(edges.begin(), edges.end(),comparator);    
    DisjointSet ds = init_ds(nb_vertices);
    int cost = 0, count = 0;
    
    for (auto &e : edges) {
        int x = e[0]; 
        int y = e[1];
        int w = e[2];
        
        if (find(ds, x) != find(ds, y)) {
            merge(ds, x, y);
            cost += w;
            ++count;
            if (count == nb_vertices - 1) break;
        }
    }

    return cost;
}