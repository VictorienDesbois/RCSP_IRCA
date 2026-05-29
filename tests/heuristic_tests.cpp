#include "heuristic.hpp"

/**
 * remark: a polytime algorithm maybe possible, but computing the heuristic
 * thanks to the reverse graph seems impossible in the presence of soft lower 
 * bounds.
 */



bool disp_heuristic_test_1() {
    const int nb_vertices = 3;
    const int dim = 0;
    const int disposable_dim = 2;
    std::vector<int> cost_idx_coll = {};
    std::vector<int> disposable_cost_idx = {};

    Graph g(nb_vertices, dim, disposable_dim, cost_idx_coll, disposable_cost_idx);

    // -------------------------------------------------
    // Graph structure
    // 0 -> 1  -> 2
    //     /_\^
    // -------------------------------------------------

    g.add_arc(0, 1, ResourceVec{}, ResourceVec{{10},{0},{30}});
    g.add_arc(1, 1, ResourceVec{}, ResourceVec{{-1},{-10},{30}});
    g.add_arc(1, 2, ResourceVec{}, ResourceVec{{5},{0},{30}});
    
    Cost result = search_dist_disposable_resource(g, 0, 2, 0);
    bool test1 = (result == 0);
    assert(test1);

    result = search_dist_disposable_resource(g, 0, 1, 0);
    bool test2 = (result == -10);
    assert(test2);
    
    result = search_dist_disposable_resource(g, 1, 2, 0);
    bool test3 = (result == 0);
    assert(test3);

    return test1 && test2 && test3;
}


bool disp_heuristic_test_2() {
    const int nb_vertices = 3;
    const int dim = 0;
    const int disposable_dim = 2;
    std::vector<int> cost_idx_coll = {};
    std::vector<int> disposable_cost_idx = {};

    Graph g(nb_vertices, dim, disposable_dim, cost_idx_coll, disposable_cost_idx);

    // -------------------------------------------------
    // Graph structure
    // 0 <-> 1  -> 2
    //      /_\^
    // -------------------------------------------------

    // first loop
    g.add_arc(0, 1, ResourceVec{}, ResourceVec{{-2},{-9},{30}});
    g.add_arc(1, 0, ResourceVec{}, ResourceVec{{1},{-10},{30}});
    // second loop
    g.add_arc(1, 1, ResourceVec{}, ResourceVec{{-1},{-9},{30}});

    g.add_arc(1, 2, ResourceVec{}, ResourceVec{{10},{0},{30}});
    
    Cost result = search_dist_disposable_resource(g, 0, 0, 0);
    bool test1 = (result == -8);
    assert(test1);

    result = search_dist_disposable_resource(g, 0, 1, 0);
    bool test2 = (result == -9);
    assert(test2);

    result = search_dist_disposable_resource(g, 0, 2, 0);
    bool test3 = (result == 1);
    assert(test3);

    return test1 && test2 && test3;
}


bool disp_heuristic_test_3() {
    // test with a DAG without negative weights

    const int nb_vertices = 5;
    const int dim = 0;
    const int disposable_dim = 2;
    std::vector<int> cost_idx_coll = {};
    std::vector<int> disposable_cost_idx = {};

    Graph g(nb_vertices, dim, disposable_dim, cost_idx_coll, disposable_cost_idx);

    // -------------------------------------------------
    // Graph structure
    // 0 -> 1 -> 4
    // |   |^   |^ 
    //  \> 2 -> 3
    // -------------------------------------------------

    g.add_arc(0, 1, ResourceVec{}, ResourceVec{{1},{5},{30}});
    g.add_arc(0, 2, ResourceVec{}, ResourceVec{{1},{10},{30}});
    g.add_arc(1, 4, ResourceVec{}, ResourceVec{{1},{0},{30}});
    g.add_arc(2, 3, ResourceVec{}, ResourceVec{{1},{15},{30}});
    g.add_arc(2, 1, ResourceVec{}, ResourceVec{{1},{0},{30}});
    g.add_arc(3, 4, ResourceVec{}, ResourceVec{{31},{0},{30}});
    
    Cost result = search_dist_disposable_resource(g, 0, 0, 0);
    bool test1 = (result == 0);
    assert(test1);

    result = search_dist_disposable_resource(g, 0, 4, 0);
    bool test2 = (result == 6);
    assert(test2);

    // vertex 4 is unreachable from vertex 3 due to upper bound resource constraint:
    // 31 > 30 implying 4 is unreachable from 3.
    result = search_dist_disposable_resource(g, 3, 4, 0);
    bool test3 = (result == COST_MAX);
    assert(test3);

    return test1 && test2 && test3;
}