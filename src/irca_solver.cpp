#include "irca_solver.hpp"



IrcaSolver::IrcaSolver(
    Graph &G,
    VertexId s,
    VertexId t,
    SolverParameters params
): 
    _G(G), 
    _instance_source(s),
    _instance_target(t),
    _parameters(params)
{
    _nb_vertices = G.get_num_vert();

    if (_parameters.activate_tree_heuristic) {
        _heuristic_type = TREE;
    } else {
        _heuristic_type = SIMPLE;
    }

    _disposable_heuristic_only = G.get_resource_dim() == 0;
    _impossible_instance = false;

    // ensure that t is has no successors.
    assert(G.get_successors(t).size() == 0);

    auto start = std::chrono::high_resolution_clock::now();
    BucketPriorityQueue Q = _pre_computation(G, s, t);
    auto precomputation_time = std::chrono::high_resolution_clock::now() - start;
    
    if (!_impossible_instance) {

        // start the search
        start = std::chrono::high_resolution_clock::now();
        Path p = search(G, s, t, Q);
        auto computation_time = std::chrono::high_resolution_clock::now() - start;
        
        // verify the path validity
        assert(G.path_checker(p) && "The path is incorrect");
        
        // if the path is valid print info
        _print_path(p);

        LOG_INFO("The path is correct.");
        LOG_INFO("Path cost: " << _total_cost);
        LOG_INFO("Number of comparisons: " << comparison_counter);
        LOG_INFO("Queue size: " << Q.size());

        // computation time of the solver
        LOG_INFO("Pre-computation time: " << std::chrono::duration<double>(precomputation_time).count());
        LOG_INFO("Computation time: " << std::chrono::duration<double>(computation_time).count());   
    }
}




IrcaSolver::~IrcaSolver() {
    for (uint i = 0; i < _nb_vertices; i++) {
        delete [] _disposable_resource_lower_bounds[i];
        if (!_disposable_heuristic_only && _heuristic_type == TREE) {
            delete [] _mandatory_cost_lower_bounds[i];
        }        
    }
    delete [] _depth_op;
}




//////////////////////
// PRE-COMPUTATIONS //
//////////////////////




void IrcaSolver::_compute_disposable_resource_lower_bounds(Graph &G, Graph &rev_G, int t, int s) {

    const uint disp_dim = rev_G.get_disposable_resource_dim();
    // init disposable resources lower bound arrays
    _disposable_resource_lower_bounds = new Cost*[_nb_vertices]();
    _depth_op = new VertexId[_nb_vertices]();
    for (uint i = 0; i < _nb_vertices; i++) {
        _disposable_resource_lower_bounds[i] = new Cost[disp_dim]();
        for (uint j = 0; j < disp_dim; j++) {
            _disposable_resource_lower_bounds[i][j] = COST_MAX;
        }
        _depth_op[i] = MAX_STATE_ID;
    }
    
    // all the disposable resources have no negative cycle by default
    _disp_res_with_negative_cycle.assign(rev_G.get_disposable_resource_dim(), false);    

    get_reachable_vertices(G, s, _depth_op); 

    HeapPriorityQueue open = HeapPriorityQueue(1024, _disposable_resource_lower_bounds, _nb_vertices);

    for (int i = 0; i < rev_G.get_disposable_resource_dim(); i++) {
        bool impossible_dijkstra = Dijkstra_disposable(
            rev_G, open, _disposable_resource_lower_bounds, _depth_op, NULL, i, t);

        if (_disposable_resource_lower_bounds[s][i] > disposable_target_upper_bound[i]) {
            int resource_above_threshold = _disposable_resource_lower_bounds[s][i];
            int u = disposable_target_upper_bound[i];
            LOG_ERROR("Impossible instance: " << resource_above_threshold << ">" << u);
            _impossible_instance = true;
            break;
        }
        
        if (impossible_dijkstra) {
            LOG_ERROR("Dijkstra have found a negative cycle");
            _disp_res_with_negative_cycle[i] = true;
        }

        LOG_INFO("- Dijkstra for resource " << i);
    }
}




void IrcaSolver::_find_mandatory_edges(Graph &G, Graph &rev_G, int t) {

    // find mandatory resources to access to the target
    std::vector<int> mandatory_resource_id;
    std::map<int, int> mandatory_resource_value;
    std::map<int, bool> can_be_candidate;
    std::map<int, std::vector<Arc>> mandatory_candidates;

    // find the "loosest" lower and upper bound for each resources
    std::vector<int> nd_target_upper_guards(G.get_resource_dim(), COST_MIN);
    std::vector<int> nd_target_lower_guards(G.get_resource_dim(), COST_MAX);
    for (Arc a: rev_G.get_successors(t)) {
        ResourceVec res_vec = a.get_resource();
        for (int i = 0; i < G.get_resource_dim(); i++) {
            if (nd_target_upper_guards[i] < res_vec.u[i]) {
                nd_target_upper_guards[i] = res_vec.u[i];
            }

            if (nd_target_lower_guards[i] > res_vec.l[i]) {
                nd_target_lower_guards[i] = res_vec.l[i];
            }
        }
    }

    if (_parameters.logging) {
        LOG_INFO("Upper bound and lower bound on guards to reach t:");
        for (int i = 0; i < G.get_resource_dim(); i++) {
            LOG_INFO("[" << nd_target_lower_guards[i] << "," <<  nd_target_upper_guards[i] << "]");
        }
    }

    for (int i = 0; i < G.get_resource_dim(); i++) {
        if (nd_target_lower_guards[i] == nd_target_upper_guards[i]) {
            // if both guards are equals, then an equality test is required to access to target t
            mandatory_resource_id.push_back(i);
            mandatory_resource_value[i] = nd_target_lower_guards[i]; 
            can_be_candidate[i] = true;
            mandatory_candidates[i] = {};
        }
    }

    for (VertexId v = 0; v < G.get_num_vert(); v++) {

        for (const Arc &succ: G.get_successors(v)) {
            ResourceVec nd_res_vec = succ.get_resource();

            for (int id: mandatory_resource_id) {
                int weight = nd_res_vec.r[id];

                // in this case we need a path to ensure that t access is possible
                if (weight != 0 && 
                    (weight < mandatory_resource_value[id] || 
                    weight > mandatory_resource_value[id])) {
                    can_be_candidate[id] = false;
                }

                // if the weight of an edge is equal to the requirement of target
                // we add the arc to the candidates.
                // (for the moment we don't manage a path = 1)
                if (weight == mandatory_resource_value[id]) {
                    mandatory_candidates[id].push_back(succ);
                }
            }
        }
    }

    std::vector<Arc> refined_candidates;
    for (auto const &key_values: mandatory_candidates) {
        int mandatory_resource_id = key_values.first;
        std::vector<Arc> rho_edges_candidate = key_values.second;

        // in the case where we might have to compute a non disposable path to access to t.
        // for instance with +2 -1 weights path to access to a [1,1] arc to reach t.
        if (!can_be_candidate[mandatory_resource_id]) {
            continue;
        }

        for (const Arc &arc: rho_edges_candidate) {
            if (std::find(refined_candidates.begin(), refined_candidates.end(), arc) != refined_candidates.end()) {
                // the arc is already inside the refined_candidates
                continue;
            }

            // TODO: when there is multiple choice for a candidate it is too complex to select the one that will ensure the h properties, how to choose fast?
            if (rho_edges_candidate.size() > 1) {
                continue;
            }

            refined_candidates.push_back(arc);
        }
    }

    _mandatory_edges = refined_candidates;

    if (_parameters.logging) {
        LOG_INFO("Mandatory edges:");
        for (const auto &edge: _mandatory_edges) {
            LOG_INFO(edge.get_from() << "->" << edge.get_to());
        }
    }
}




void IrcaSolver::_compute_mandatory_edges_lower_bounds(Graph &rev_G) {

    int dist_id = 0;
    const uint mandatory_dist_size = _mandatory_edges.size() * 2; 
    
    // init the dist array storing mandatory edges endpoint distances to other vertices
    _mandatory_cost_lower_bounds = new Cost*[_nb_vertices]();
    for (uint v = 0; v < _nb_vertices; v++) {
        _mandatory_cost_lower_bounds[v] = new Cost[mandatory_dist_size]();
        for (uint j = 0; j < mandatory_dist_size; j++) {
            _mandatory_cost_lower_bounds[v][j] = COST_MAX;
        }
    }

    HeapPriorityQueue open = HeapPriorityQueue(1024, _mandatory_cost_lower_bounds, _nb_vertices);
    for (Arc a: _mandatory_edges) {
        int u = a.get_from();
        int v = a.get_to();

        if (_parameters.logging){
            LOG_INFO("compute non disposable dist for vertices " << u << " and " << v);
        }

        _mandatory_vert_to_dist_id[u] = dist_id;
        bool impossible_dijkstra = Dijkstra_mandatory_edges(
            rev_G, open, _mandatory_cost_lower_bounds, _depth_op, NULL,
            dist_id, // id associated with u
            u // compute for mandatory edge from
        );
        dist_id++;

        _mandatory_vert_to_dist_id[v] = dist_id;
        impossible_dijkstra = Dijkstra_mandatory_edges(
            rev_G, open, _mandatory_cost_lower_bounds, _depth_op, NULL,
            dist_id, // id associated with v
            v // compute for mandatory edge to
        );
        dist_id++;

        if (impossible_dijkstra) {
            LOG_ERROR("There is a negative cycle reachable from vertex " << 
                      u << " or " << v << " for the disposable resource cost.");
        }
    }

    // use ``_mandatory_cost_lower_bounds[x][_mandatory_vert_to_dist_id[u]]`` 
    // to obtain the lower bound dist from x to u.
}




BucketPriorityQueue IrcaSolver::_pre_computation(
    Graph &G,
    int s,
    int t
) {
    const uint cost_id = 0; // the first resource is the cost
    _impossible_instance = false;
    
    // for each disposable resource, compute Dijkstra with re-expansion 
    // to fill the lower bound arrays
    Graph rev_G = G.get_reverse();

    // initialize the maximal upper guard to reach target t
    disposable_target_upper_bound.resize(G.get_disposable_resource_dim(), COST_MIN);
    for (Arc a: rev_G.get_successors(t)) {
        for (int i = 0; i < G.get_disposable_resource_dim(); i++) {
            if (disposable_target_upper_bound[i] < a.get_disposable_resource().u[i]) {
                disposable_target_upper_bound[i] = a.get_disposable_resource().u[i];
            }
        }
    }

    for (int i = 0; i < G.get_disposable_resource_dim(); i++) {
        LOG_INFO("Disposable upper guard " << i << " to target t=" << disposable_target_upper_bound[i]);
    }

    // pre-compute disposable distances and lower bounds 
    // there is always a disposable resource: the cost
    if (_parameters.logging) {
        LOG_INFO("Pre-compute disposable resources lower bounds.");
    }

    /**
     * Compute a lower bound for shortest paths of all disposable resources from target to all vertices
     */
    _compute_disposable_resource_lower_bounds(G, rev_G, t, s);

    if (_heuristic_type == TREE) {
        if (_parameters.logging) {
            LOG_INFO("Pre-compute mandatory edges data.");
        }
        
        /**
         * Compute a lower bound for shortest paths of all mandatory edges 
         */
        _find_mandatory_edges(G, rev_G, t);
        _compute_mandatory_edges_lower_bounds(rev_G);
    }

    // TODO: if negative cycle, max_delta_cost will be computed within the search loop of IRCA*
    Cost max_delta_cost = find_max_delta_cost(G, _disposable_resource_lower_bounds, cost_id);
    if (_parameters.logging) {
        LOG_INFO("Max delta cost: " << max_delta_cost);
    }

    // have the value ``_disposable_resource_lower_bounds[s][cost_id]``
    Cost heuristic_s_to_t = _get_dist_disposable_resource(G, s, t, 0);
    BucketPriorityQueue bucket_open = BucketPriorityQueue(
        1, heuristic_s_to_t, max_delta_cost);

    return bucket_open;
}





/////////////////////////////////
// HEURISTICS AND LOWER BOUNDS //
/////////////////////////////////




HGraphData IrcaSolver::_construct_H_vertices(
    std::vector<bool> &visited_edges,
    int succ_vertex
) {
    std::vector<std::vector<int>> H_vertices;
    
    int id = 0;
    int min_dist_to_tree = COST_MAX;
    int min_dist_to_target = COST_MAX;

    for (Arc a: _mandatory_edges) {
        // filter visited edges in the path
        if (!visited_edges[id]) {

            int u = a.get_from();
            int current_dist_to_tree = _mandatory_cost_lower_bounds[succ_vertex][_mandatory_vert_to_dist_id[u]];

            if (current_dist_to_tree < min_dist_to_tree) {
                min_dist_to_tree = current_dist_to_tree;
            }

            int v = a.get_to();
            
            int current_dist_to_target = _disposable_resource_lower_bounds[v][0];
            
            if (current_dist_to_target < min_dist_to_target) {
                min_dist_to_target = current_dist_to_target;
            }
            
            int w_uv = a.get_disposable_resource().r[0]; // weight from u to v
            H_vertices.push_back({u, v, w_uv});
        }
        id++;
    }

    // all mandatory edges have been visited
    if (H_vertices.size() == 0) {
        min_dist_to_tree = 0;
        min_dist_to_target = _disposable_resource_lower_bounds[succ_vertex][0];
    }

    _current_visited_mandatory_edges = visited_edges;

    return HGraphData {
        H_vertices,
        H_vertices.size(),
        min_dist_to_tree,
        min_dist_to_target
    };
}




int IrcaSolver::_get_min_span_tree_cost(
    std::vector<std::vector<int>> &H_vertices,
    size_t nb_H_vertices
) {

    // create the complete graph H
    std::vector<std::vector<int>> H_edges;
    
    for (size_t u = 0; u < nb_H_vertices; u++) {
        for (size_t v = 0; v < nb_H_vertices; v++) {
            if (u == v) {
                continue;
            }

            VertexId mand_vert_u1 = H_vertices[u][0];
            VertexId mand_vert_v1 = H_vertices[u][1];

            VertexId mand_vert_u2 = H_vertices[v][0];
            VertexId mand_vert_v2 = H_vertices[v][1];

            Cost dist_uv = _get_dist_disposable_resource(_G, mand_vert_v1, mand_vert_u2, 0);
            Cost dist_vu = _get_dist_disposable_resource(_G, mand_vert_v2, mand_vert_u1, 0);
            
            // chose minimal dist to construct an undirected graph
            if (dist_uv <= dist_vu) {
                H_edges.push_back({
                    (int)u, (int)v, dist_uv});
            } else {
                H_edges.push_back({
                    (int)v, (int)u, dist_vu});
            }
        }
    }

    int edge_cost_sum = 0;
    // the sum of all mandatory edges need to be added to to the min tree cost
    for (auto h: H_vertices) {
        edge_cost_sum += h[2];
    }

    return Kruskal(nb_H_vertices, H_edges) + edge_cost_sum;
}




MandatoryEdgesData IrcaSolver::_get_heuristic_data(LabelPtr parent, const Arc &succ) {
    bool compute_min_span_tree_cost = false;
    std::vector<bool> visited_edges(_mandatory_edges.size(), false);

    if (parent == nullptr) {
        // initialization: no edge have been visited
        compute_min_span_tree_cost = true;
        return MandatoryEdgesData {
            visited_edges, // no mandatory edges have been visited
            compute_min_span_tree_cost // we need to initialize the min span tree
        };
    }

    if (parent->parent != nullptr) {
        visited_edges = _label_to_nd_heuristic_data[parent].mandatory_edges_visited;
    } else { // at nullptr we need to have the base span tree cost
        compute_min_span_tree_cost = true;
    }

    auto it = std::find(_mandatory_edges.begin(), _mandatory_edges.end(), succ);
    if (it != _mandatory_edges.end()) {
        // if successor is a mandatory edge, the min span tree needs to be recomputed
        int visited_id = std::distance(_mandatory_edges.begin(), it);
        visited_edges[visited_id] = true;
        compute_min_span_tree_cost = true;
    }

    return MandatoryEdgesData {
        visited_edges,
        compute_min_span_tree_cost
    };
}




int IrcaSolver::_compute_tree_heuristic(LabelPtr parent, const Arc &succ) {

    MandatoryEdgesData inputs = _get_heuristic_data(parent, succ);

    
    HGraphData H_data = _construct_H_vertices(inputs.mandatory_edges_visited, succ.get_to());
    _current_min_span_tree_cost = 0;
    
    if (inputs.need_to_compute_span_tree) {
        _current_min_span_tree_cost = _get_min_span_tree_cost(H_data.H_vertices, H_data.H_nb_vertices);
    } else {
        // if the current vertex is not the source
        // then use a min span tree already computed
        assert(parent != nullptr); 
        _current_min_span_tree_cost = _label_to_nd_heuristic_data[parent].min_span_tree;
    }
    
    int h = H_data.min_dist_to_tree + _current_min_span_tree_cost + H_data.min_dist_to_target;

    return h;
}




int IrcaSolver::_compute_simple_heuristic(VertexId v) {
    return _disposable_resource_lower_bounds[(int)v][0]; // return dist(v,t) 
}




int IrcaSolver::_get_h(LabelPtr parent, const Arc &succ) {
    switch (_heuristic_type) {
        case TREE:
            return _compute_tree_heuristic(parent, succ);
            break;

        default:
            return _compute_simple_heuristic(succ.get_to());
    }
}



Cost IrcaSolver::_get_dist_disposable_resource(
    Graph &G,
    VertexId source,
    VertexId target,
    size_t disp_resource_id
) {
    if (!_disp_res_with_negative_cycle[disp_resource_id]) {
        // if the disposable resource have no negative cycle reachable from source

        if (target == _instance_target) { 
            // the target is the target vertex of the instance
            return _disposable_resource_lower_bounds[source][disp_resource_id];
        } else { 
            // the target is one of our mandatory edge
            return _mandatory_cost_lower_bounds[source][_mandatory_vert_to_dist_id[target]];
            // use ``_mandatory_cost_lower_bounds[u][_mandatory_vert_to_dist_id[v]]`` 
            // to obtain the lower bound dist from u to v.
        }

    } else {
        // in this case there is a negative cycle and we need to use a simple search
        // algorithm without heuristic to give the lower bound for the disposable resource
        return search_dist_disposable_resource(G, source, target, disp_resource_id);
    }
}




/////////////////////
// IRCA* ALGORITHM //
/////////////////////




Path IrcaSolver::search(
    Graph &G,
    VertexId s,
    VertexId t,
    BucketPriorityQueue &Q
) {

    auto start = std::chrono::high_resolution_clock::now();

    Path p;
    _total_cost = 0;

    Cost delta_f = 0;
    Cost max_delta_cost = 0;
    const bool q_resize = _disp_res_with_negative_cycle[0];

    // init label collections
    std::vector<Labels> map_vert_label;
    for (VertexId i = 0; i < G.get_num_vert(); i++) {
        map_vert_label.push_back(Labels(i));
    }

    // init first label
    std::vector<int> res_acc(G.get_resource_dim(),0);
    std::vector<int> disp_res_acc(G.get_disposable_resource_dim(),0);
    Path empty_path;

    LabelPtr parent = nullptr;
    Arc empty_succ = Arc();
    int heuristic = _get_h(parent, empty_succ);
    
    Label first_label = {
        false,
        s,
        0,
        heuristic,
        res_acc,
        disp_res_acc,
        parent,
        0
    };
    LabelPtr l = std::make_shared<Label>(first_label);

    Q.push(l);

    // log utils
    const int step_log = 20000;
    int step_counter = 0;

    while (Q.size() > 0) {
        auto duration = std::chrono::high_resolution_clock::now() - start;
        if (std::chrono::duration<double>(duration).count() >= 1200.0f) {
            break;
        }

        l = Q.pop();
        step_counter++;
        
        // follow the evolution of the algorithm
        if (_parameters.logging && step_counter%step_log == 0) {
            LOG_INFO("label pop: " << l->vertex);
            LOG_INFO("label.h= " << l->estimate_remaining_cost);
            LOG_INFO("label.f= " << l->cost + l->estimate_remaining_cost);
            LOG_INFO("Queue size: " << Q.size());
            Path current_p = _get_path(l);
            _print_path(current_p);
        }


        if (l->vertex == t) { // we consider that t have no outgoing edges.
            if (_parameters.logging) {
                for (auto acc: l->disp_resource_acc) LOG_INFO("disposable resource acc=" << acc);
                for (auto acc: l->resource_acc) LOG_INFO("non-disposable resource acc=" << acc);
            }

            _total_cost = l->disp_resource_acc[0];
            p = _get_path(l); // the target is reached means the search ends
            break;
        }

        int v = l->vertex;
        
        if (_parameters.activate_optim) { // uses optimized
            if (map_vert_label[v].is_label_dominated(l)) {
                continue;
            }
            map_vert_label[v].clean_and_insert();
        } else { // uses original implementation
            if (map_vert_label[v].is_label_dominated_no_optim(l)) {
                continue;
            }
            map_vert_label[v].clean_and_insert_no_optim();
        }
        
        for (const Arc& succ: G.get_successors(v)) {

            std::vector<int> non_disposable_acc = vec_add(
                l->resource_acc, 
                succ.get_resource().r);

            std::vector<int> disposable_acc = vec_add_max(
                l->disp_resource_acc, 
                succ.get_disposable_resource().r, 
                succ.get_disposable_resource().l);
            
            int heuristic = _get_h(l, succ);

            if (q_resize) { 
                // in case of negative cycle the delta cost is not pre computed.
                delta_f = heuristic - l->estimate_remaining_cost + succ.get_costs()[0];
                if (delta_f > max_delta_cost) {
                    // resize the priority queue if a greater delta cost is found.
                    max_delta_cost = delta_f;
                    Q.resize(max_delta_cost+1);
                }
            }

            Label new_label = {
                false,
                succ.get_to(),
                disposable_acc[0],
                heuristic,
                non_disposable_acc,
                disposable_acc,
                l,
                succ.get_id()
            };
            
            LabelPtr new_l = std::make_shared<Label>(new_label);
            
            if (_prune_by_resource_consumption(new_l, succ, G.get_disposable_resource_dim())) {  
                continue;
            }

            if (_heuristic_type == TREE && G.get_resource_dim() > 0) {
                // memoization of visited edges
                _label_to_nd_heuristic_data[new_l] = {
                    _current_visited_mandatory_edges,
                    _current_min_span_tree_cost
                };
            }
            Q.push(new_l);
        }
    }

    LOG_INFO("Number of steps: " << step_counter);

    return p;
}




bool IrcaSolver::_prune_by_resource_consumption(
    LabelPtr l, 
    const Arc &a, 
    const int nb_disposable_resources
) {
    /**
     * Prune by lower bounds
     */

    std::vector<int> resource_acc(nb_disposable_resources, 0);
    for (int i = 0; i < nb_disposable_resources; i++) {
        // get the value of ``_disposable_resource_lower_bounds[a.get_to()][i]``
        Cost _disp_lower_bound = _get_dist_disposable_resource(_G, a.get_to(), _instance_target, i);
        resource_acc[i] = l->disp_resource_acc[i] + _disp_lower_bound;
    }
    std::vector<int> resource_limit = disposable_target_upper_bound;

    if (!vec_less_or_equal(resource_acc, resource_limit)) {
        return true;
    }

    /**
     * For non disposable resources
     */

    const size_t nb_resources = l->resource_acc.size();
    for (size_t i = 0; i < nb_resources; i++) {
        if (l->resource_acc[i] < a.get_resource().l[i] ||
            l->resource_acc[i] > a.get_resource().u[i]) {
                return true;
            }
    }

    /**
     * For disposable resources
     */

    for (int i = 0; i < nb_disposable_resources; i++) {
        if (l->disp_resource_acc[i] > a.get_disposable_resource().u[i]) {
            return true;
        }
    } 
 

    return false;
}




/**
 * HELPERS
 */




Path IrcaSolver::_get_path(LabelPtr l) {
    LabelPtr current_ptr = l;
    Path result;

    while (current_ptr != nullptr) {
        result.insert(std::begin(result), std::pair<int,int>(current_ptr->arc_id, current_ptr->vertex));
        current_ptr = current_ptr->parent;
    }
    
    return result;
}




void IrcaSolver::_print_path(Path &p) {
    std::cerr << "---" << std::endl;
    LOG_INFO("Path size: " << p.size());
    for (std::pair<int,int> e: p) {
        std::cerr << e.second << " ";
    }
    std::cerr << std::endl;
}
