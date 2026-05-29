#include "tests.hpp"


bool bucket_queue_test_1() {
    // test resize
    
    // a bucket can contain at most 1 label
    uint bucket_size = 1;
    // a shortest path cost from s to t. 
    Cost heuristic_s_to_t = -100;
    // the max delta cost have not been computed and must be updated
    Cost max_delta_cost = 0;

    BucketPriorityQueue Q = BucketPriorityQueue(bucket_size, heuristic_s_to_t, max_delta_cost);

    Label l1 = {false, 1, 0, heuristic_s_to_t, {}, {}, nullptr, 0};
    LabelPtr l1_ptr = std::make_shared<Label>(l1);
    assert(l1_ptr->estimate_remaining_cost + l1_ptr->cost == -100);
    // f(l1) = 0 - 100 = -100

    Q.push(l1_ptr);

    // new max delta cost:

    Cost heuristic = -95;
    /**
     * due to the consistency of the heuristic we have
     * h(u) <= h(v) + cost(uv), implying
     *  0   <= (h(v) + cost(uv)) - h(u)
     */
    Cost g_cost = 5;
    Cost delta_f = (heuristic + g_cost) - l1_ptr->estimate_remaining_cost; // (-95 + 5) + 100 = 10
    max_delta_cost = delta_f;

    Q.resize(max_delta_cost+1);

    Label l2 = {false, 1, g_cost, heuristic, {}, {}, l1_ptr, 0};
    LabelPtr l2_ptr = std::make_shared<Label>(l2);
    Cost f_l2 = l2_ptr->estimate_remaining_cost + l2_ptr->cost;
    assert(f_l2 == -90);
    // f(l2) = 10 - 95 = -90

    g_cost = 3;
    Label l3 = {false, 1, g_cost, heuristic, {}, {}, l1_ptr, 0};
    LabelPtr l3_ptr = std::make_shared<Label>(l3);
    Cost f_l3 = l3_ptr->estimate_remaining_cost + l3_ptr->cost;
    assert(f_l3 == -92);
    // f(l3) = 3 - 95 = -92

    Q.push(l2_ptr);
    Q.push(l3_ptr);
    
    /**
     * before queue extraction:
     *  
     * We have f(l1) < f(l3) < f(l2)
     * -100 < -92 < -90
     * 
     * the max cursor of the queue is equal to 10+1 = 11
     * 
     * id(l1) = ((-100+100) / 1) % 16 = 0 % 11 = 0
     * id(l2) = (( -90+100) / 1) % 16 = 10 % 11 = 10
     * id(l3) = (( -92+100) / 1) % 16 = 8 % 11 = 8
     */

    LabelPtr first_pop = Q.pop();
    assert(first_pop == l1_ptr);
    
    LabelPtr second_pop = Q.pop();
    assert(second_pop == l3_ptr);

    LabelPtr third_pop = Q.pop();
    assert(third_pop == l2_ptr);

    return true;
}


bool bucket_queue_test_2() {
    /**
     * After popping 100, the window advances to f_min = 101,
     * and a new label with f = 103 should wrap to the first 
     * bucket slot.
     */

    const uint bucket_size = 1;
    const Cost initial_fmin = 100;
    const Cost max_delta_cost = 3;

    BucketPriorityQueue Q(bucket_size, initial_fmin, max_delta_cost);

    auto make_label = [](Cost f) {
        return std::make_shared<Label>(Label{
            false, 1, 0, f, {}, {}, nullptr, 0
        });
    };

    LabelPtr l0 = make_label(100);
    LabelPtr l1 = make_label(101);
    LabelPtr l2 = make_label(102);
    
    Q.push(l0);
    Q.push(l1);
    Q.push(l2);
    
    assert(Q.pop() == l0);
    
    assert(Q.peek() == l1);
    assert(Q.current_f() == 101);
    
    /**
     * This new label is now inserted with the updated f_min.
     * 
     * Q.pop() call peek() the offset is equal to 2 due to the
     * fact that there is l1 and l2 in Q.
     * 
     * hence cyclic id of l3 = ((103 - 101) / 1 + offset) % 4 = 
     * (2 + 2) % 4 = 0
     */
    LabelPtr l3 = make_label(103);
    Q.push(l3);


    /**
     * Before extracting any label from Q we have the following order
     * 
     * f(l1) < f(l2) < f(l3)
     * 101 < 102 < 103
     */
    assert(Q.pop() == l1);
    assert(Q.pop() == l2);
    assert(Q.pop() == l3);

    return true;
}
