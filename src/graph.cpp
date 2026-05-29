#include "graph.hpp"


/**
 * Edge of DiGraph methods
 */

Arc::Arc(
    VertexId from,
    VertexId to,
    uint id,
    ResourceVec res,
    ResourceVec disposable_res,
    std::vector<int> cost_idx,
    std::vector<int> disposable_cost_idx
) : 
    _to(to),
    _from(from),
    _id(id),
    _res(res),
    _disposable_res(disposable_res)
{
    for (int i: cost_idx) {
        _costs.push_back(_res.r[i]);
    }

    for (int i: disposable_cost_idx) {
        _costs.push_back(_disposable_res.r[i]);
    }
}

VertexId Arc::get_from() const { 
    return _from; 
}

VertexId Arc::get_to() const { 
    return _to; 
}

uint Arc::get_id() const {
    return _id;
}

const std::vector<int>& Arc::get_costs() const { 
    return _costs; 
}

int Arc::get_cost(uint cost_id) {
    assert(cost_id < _costs.size() && "The cost_id is greater than the cost vector size");
    return _costs[cost_id];
}

const ResourceVec& Arc::get_resource() const {
    return _res;
}

const ResourceVec& Arc::get_disposable_resource() const {
    return _disposable_res;
}


/**
 * Graph methods
 */

Graph::Graph() {};

Graph::Graph(
    int n, 
    int dim,
    int disposable_dim, 
    std::vector<int> cost_idx, 
    std::vector<int> disposable_cost_idx
) : _n(n), 
    _dim(dim), 
    _disposable_dim(disposable_dim), 
    _cost_idx(cost_idx), 
    _disposable_cost_idx(disposable_cost_idx),
    adj(n)
    {}


void Graph::set_target(int target) {
    assert(target < (int)adj.size());
    _tgt = target;
}

void Graph::set_source(int source) {
    assert(source < (int)adj.size());
    _src = source;
}

VertexId Graph::get_source() const { return _src; }
VertexId Graph::get_target() const { return _tgt; }


void Graph::add_arc(int u, int v, ResourceVec res, ResourceVec disposable_res) {
    if (u >= (int)adj.size() || v >= (int)adj.size()) {
        if (u >= v) { extend_adj_list(u); }
        else { extend_adj_list(v); }
    }

    assert(u < (int)adj.size() && v < (int)adj.size());
    
    // count if multiple arc with the same uv is inserted in the graph
    std::pair<int,int> key = std::pair<int,int>(u,v);
    if (arc_count.find(key) == arc_count.end()) {
        arc_count[key] = 0;
    } else {
        arc_count[key]++;
    }

    adj[u].push_back(Arc(u, v, arc_count[key], res, disposable_res, _cost_idx, _disposable_cost_idx));
}


void Graph::extend_adj_list(size_t max_element) {
    _n = max_element+1;
    adj.resize(_n);
}

std::vector<Arc> Graph::get_arc(VertexId u, VertexId v) {
    std::vector<Arc> result;

    for (Arc a: adj[u]) {
        if (a.get_to() == v) {
            result.push_back(a);
        }
    }

    return result;
}

VertexId Graph::get_num_vert() const { 
    return _n; 
}

int Graph::get_resource_dim() const { 
    return _dim; 
}

int Graph::get_disposable_resource_dim() const {
    return _disposable_dim;
}

int Graph::get_cost_dim() const {
    return _cost_idx.size() + _disposable_cost_idx.size();
}

const std::vector<Arc>& Graph::get_successors(VertexId v) const {
    assert((v < get_num_vert()) && "The given vertex is not in the graph.");
    return adj[v];
}

const std::vector<std::vector<Arc>>& Graph::get_adj_list() const { 
    return adj; 
}


std::string Graph::adj_list_to_str() {
    std::ostringstream out;

    for (size_t i = 0; i < adj.size(); ++i) {
        out << "Vertex " << i << ": ";

        if (adj[i].empty()) {
            out << "(no outgoing arcs)";
        } else {
            for (Arc a : adj[i]) {
                out << a.get_from() << " -> " << a.get_to() << "  ";
            }
        }
        out << '\n';
    }

    return out.str();
}


bool Graph::path_checker(Path &p) {

    std::vector<int> d_resource_acc(_disposable_dim);
    std::vector<int> nd_resource_acc(_dim);

    for (size_t i = 0; i < p.size(); i++) {
        int u = p[i].second;
        
        if (i < p.size()-1) {
            int arc_id = p[i+1].first;
            int v = p[i+1].second;

            std::vector<Arc> arcs = get_arc(u,v); 
            Arc a = arcs[arc_id];
            
            ResourceVec a_d = a.get_disposable_resource();
            d_resource_acc = vec_add_max(d_resource_acc, a_d.r, a_d.l);
            if (!a_d.in_interval(d_resource_acc)) {
                return false;
            }

            ResourceVec a_nd = a.get_resource();
            nd_resource_acc = vec_add(nd_resource_acc, a_nd.r);
            if (!a_nd.in_interval(nd_resource_acc)) {
                return false;
            }
        }
    }

    return true;
}


Graph Graph::get_reverse() {
    Graph rev_G = Graph(
        _n,
        _dim,
        _disposable_dim,
        _cost_idx,
        _disposable_cost_idx
    );

    for (std::vector<Arc> vec_a: adj) {
        for (Arc a: vec_a) {
            rev_G.add_arc(a.get_to(), a.get_from(), a.get_resource(), a.get_disposable_resource());
        }
    }

    return rev_G;
}