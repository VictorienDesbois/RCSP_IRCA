#include "nwrca_solver.hpp"


NwrcaSolver::NwrcaSolver() {}




NwrcaSolver::NwrcaSolver(
    Graph &G,
    int s,
    int t
) {
    auto start = std::chrono::high_resolution_clock::now();
    BucketPriorityQueue Q = pre_computation(G, s, t);
    auto precomputation_time = std::chrono::high_resolution_clock::now() - start;

    start = std::chrono::high_resolution_clock::now();
    std::vector<LabelPtr> results = search(G, s, t, _heuristics, _heuristics, Q);
    auto computation_time = std::chrono::high_resolution_clock::now() - start;
    
    LOG_INFO("Number of comparisons: " << comparison_counter);
    LOG_INFO("Queue size: " << Q.size());
    LOG_INFO("Numbers of results: " << results.size());

    int i = 0;
    std::vector<std::vector<int>> paths;
    for (LabelPtr l: results) {
        i++;
        std::vector<int> current_path;
        LOG_INFO("Path nb " << i);
        std::cerr << l->vertex;
        current_path.push_back(l->vertex);
        while (l->parent != nullptr) {
            l = l->parent;
            std::cerr << " " << l->vertex;
            current_path.insert(current_path.begin(), l->vertex);
        }
        std::cerr << std::endl;
        LOG_INFO("Path size: " << current_path.size());
        paths.push_back(current_path);
    }

    save_result(paths, "results");

    LOG_INFO("Pre-computation time: " << std::chrono::duration<double>(precomputation_time).count());
    LOG_INFO("Computation time: " << std::chrono::duration<double>(computation_time).count());
}




NwrcaSolver::~NwrcaSolver() {
    for (uint i = 0; i < _nb_vertices; i++) {
        delete [] _heuristics[i];
    }
    delete [] _depth_op;
}




void NwrcaSolver::save_result(
    const std::vector<std::vector<int>> &results, 
    const std::string &filename
) {

    std::ofstream out(filename);
    if (!out.is_open()) {
        LOG_ERROR("could not open file " << filename);
        return;
    }

    int i = 0;
    for (std::vector<int> p : results) {
        ++i;
        out << "path nb " << i << std::endl;

        if (!p.empty()) {
            for (int v : p) {
                out << v << ",";
            }
        }

        out << std::endl;
    }

    out.close();
}




BucketPriorityQueue NwrcaSolver::pre_computation(
    Graph &G,
    int s,
    int t
) {
    const uint cost_id = 0;

    _nb_vertices = G.get_num_vert();
    const uint disp_dim = G.get_disposable_resource_dim();

    _heuristics = new Cost*[_nb_vertices]();
    _depth_op = new VertexId[_nb_vertices]();

    // init heuristics and depth op arrays
    for (uint i = 0; i < _nb_vertices; i++) {
        _heuristics[i] = new Cost[disp_dim]();
        for (uint j = 0; j < disp_dim; j++) {
            _heuristics[i][j] = COST_MAX;
        }
        _depth_op[i] = MAX_STATE_ID;
    }

    // fill the depth_op array
    get_reachable_vertices(G, s, _depth_op); 

    bool has_negative_cycle = false;
    
    // for each disposable resource, compute Dijkstra with re-expansion to fill the heuristic array
    Graph rev_G = G.get_reverse();
    HeapPriorityQueue open = HeapPriorityQueue(1024, _heuristics, _nb_vertices);
    for (uint i = 0; i < disp_dim; i++) {

        has_negative_cycle = Dijkstra_disposable(
            rev_G, 
            open,
            _heuristics,
            _depth_op,
            NULL,
            i,
            t
        );
        
        if (has_negative_cycle) {
            LOG_ERROR("Negative cycle detected");
        }

        LOG_INFO(" | Dijkstra for resource " << i);
    }

    if (!has_negative_cycle) {
        LOG_INFO("Dijkstra does not find negative cycles");
    }

    Cost max_delta_cost = find_max_delta_cost(G, _heuristics, cost_id);
    BucketPriorityQueue bucket_open = BucketPriorityQueue(1, _heuristics[s][cost_id], max_delta_cost);

    return bucket_open;
}




std::vector<LabelPtr> NwrcaSolver::search(
    Graph &G,
    int s,
    int t,
    CostArray cost_heuristics,
    CostArray resource_heuristics,
    BucketPriorityQueue &Q
) {

    // init upper bound
    int upper_bound = INT_MAX;

    auto start = std::chrono::high_resolution_clock::now();

    // init label collection
    std::vector<std::vector<LabelPtr>> map_vert_label;
    
    // init heuristics and label collections
    for (int i = 0; i < (int)G.get_num_vert(); i++) {
        std::vector<LabelPtr> label_coll;
        map_vert_label.push_back(label_coll);
    }

    // init first label
    std::vector<int> res_acc(G.get_resource_dim(),0);
    std::vector<int> disp_res_acc(G.get_disposable_resource_dim(),0);
    Path empty_path;
    Label first_label = {
        false,
        (VertexId)s,
        0,
        cost_heuristics[s][0],
        res_acc,
        disp_res_acc,
        nullptr,
        0
    };

    LabelPtr l = std::make_shared<Label>(first_label);

    std::vector<int> disp_resource_heuristic_vector;
    for (int i = 0; i < G.get_disposable_resource_dim(); i++) {
        disp_resource_heuristic_vector.push_back(resource_heuristics[s][i]);
    }
    std::vector<int> resource_estimate = vec_add(l->disp_resource_acc, disp_resource_heuristic_vector);
    std::vector<int> resource_limit = G.get_successors(s)[0].get_disposable_resource().u;

    if (vec_less_or_equal(resource_estimate, resource_limit)) {  
        Q.push(l);
    }

    while (Q.size() > 0) {
        auto duration = std::chrono::high_resolution_clock::now() - start;

        l = Q.pop();
        
        if (l->cost + l->estimate_remaining_cost > upper_bound) {
            break;
        }

        int v = l->vertex;

        if (_is_label_dominated(l, map_vert_label[v])) {
            continue; // don't expand the label if it is dominated
        } 

        _remove_dominated_labels(l, map_vert_label[v]);
        _add_non_dominated_label(l, map_vert_label[v]);

        if (l->vertex == (VertexId)t) {
            upper_bound = l->cost + l->estimate_remaining_cost;
            continue;
        }
        
        for (const Arc& succ: G.get_successors(v)) {
            Label new_label = {
                false,
                succ.get_to(),
                l->cost + succ.get_costs()[0], 
                cost_heuristics[succ.get_to()][0],
                vec_add(l->resource_acc, succ.get_resource().r),
                vec_add_max(l->disp_resource_acc, succ.get_disposable_resource().r, succ.get_disposable_resource().l),
                l,
                succ.get_id()
            };
            LabelPtr new_l = std::make_shared<Label>(new_label);

            if (_prune_by_resource_consumption(new_l, succ, G.get_disposable_resource_dim(), resource_heuristics)) {  
                continue;
            }

            Q.push(new_l);
        }
    }

    return map_vert_label[t];
}




bool NwrcaSolver::_is_label_dominated(
    LabelPtr l, 
    std::vector<LabelPtr> &label_collection
) {
    bool dominated = false; 

    for (LabelPtr label: label_collection) {
        if (vec_less_or_equal(label->disp_resource_acc, l->disp_resource_acc)) { 
            dominated = true;
            break;
        }
    }

    return dominated;
}




void NwrcaSolver::_remove_dominated_labels(
    LabelPtr l, 
    std::vector<LabelPtr> &label_collection
) {
    int nb_labels = label_collection.size();
    int i = 0;

    while (i < nb_labels) {
        LabelPtr label = label_collection[i];
        
        if (vec_less_or_equal(l->disp_resource_acc, label->disp_resource_acc)) {
            label_collection.erase(label_collection.begin() + i);
            nb_labels--;
        } else {
            i++;
        }
    }
}




bool NwrcaSolver::_lex_less(
    LabelPtr l1,
    LabelPtr l2
) {
    for (size_t i = 0; i < l1->disp_resource_acc.size(); i++) {
        if (l1->disp_resource_acc[i] < l2->disp_resource_acc[i]) {
            return true;
        } else if (l1->disp_resource_acc[i] > l2->disp_resource_acc[i]) {
            return false;
        }
    }

    return false;
}




void NwrcaSolver::_add_non_dominated_label(
    LabelPtr l, 
    std::vector<LabelPtr> &label_collection
) {
    size_t idx = label_collection.size();

    for (size_t i = 0; i < label_collection.size(); i++) {
        if (_lex_less(l, label_collection[i])) {
            idx = i;
            break;
        }
    }

    label_collection.insert(label_collection.begin() + idx, l);
}




bool NwrcaSolver::_prune_by_resource_consumption(
    LabelPtr l, 
    const Arc &a, 
    const int nb_disposable_resources,
    CostArray resource_heuristics
) {
    std::vector<int> disp_resource_heuristic_vector;
    for (int i = 0; i < nb_disposable_resources; i++) {
        disp_resource_heuristic_vector.push_back(resource_heuristics[a.get_to()][i]);
    }
    std::vector<int> resource_estimate = vec_add(l->disp_resource_acc, disp_resource_heuristic_vector);
    std::vector<int> resource_limit = a.get_disposable_resource().u;

    return !vec_less_or_equal(resource_estimate, resource_limit);
}




bool NwrcaSolver::_check_resource_consumption() {
    return false;
}