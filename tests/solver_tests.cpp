#include "tests.hpp"




bool solver_test_1() {

    const int V = 6;
    const int dimension = 1;
    const int disposable_dim = 0;
    std::vector<int> cost_idx_coll = {};
    std::vector<int> disposable_cost_idx = {};
    
    Graph loop_g(V, dimension, disposable_dim, cost_idx_coll, disposable_cost_idx);

    // -------------------------------------------------
    // Graph structure
    //
    //   -1  [0,0]
    // 0 -> 1 -> 2
    //     / ^
    //    /__|
    //     +1
    // Each edge has: (r1, r2)
    // -------------------------------------------------
    
    loop_g.add_arc(0, 1, ResourceVec{{-1},{-1},{1}}, ResourceVec{});
    loop_g.add_arc(1, 1, ResourceVec{{1},{-1},{1}}, ResourceVec{});
    loop_g.add_arc(1, 2, ResourceVec{{0},{0},{0}}, ResourceVec{}); // ensure that the resource is between [0,0]

    return false;
}


bool solver_test_2() {
    
    const int V = 4;
    const int dimension = 1;
    const int disposable_dim = 1;
    std::vector<int> cost_idx_coll = {};
    std::vector<int> disposable_cost_idx = {0};
    
    Graph loop_g(V, dimension, disposable_dim, cost_idx_coll, disposable_cost_idx);

    // -------------------------------------------------
    // Graph structure
    //
    //   -1  [0,0]
    // 0 -> 1 -> 3
    //     /  ^
    //    /_2_|
    //     +1
    // Each edge has: (r1, r2)
    // -------------------------------------------------

    loop_g.add_arc(0, 1, ResourceVec{{1},{-1},{1}}, ResourceVec{{1},{-1000},{1000}});
    loop_g.add_arc(1, 2, ResourceVec{{-1},{-1},{1}}, ResourceVec{{1},{-1000},{1000}});
    loop_g.add_arc(2, 1, ResourceVec{{0},{-1},{1}}, ResourceVec{{1},{-1000},{1000}});
    loop_g.add_arc(1, 3, ResourceVec{{0},{0},{0}}, ResourceVec{{1},{-1000},{1000}});

    return false;
}