#include "utils.hpp"


size_t comparison_counter = 0;

/**
 * Vector operations
 */

bool vec_less_or_equal (const std::vector<int> &vec_1, const std::vector<int> &vec_2) {
    assert(vec_1.size() == vec_2.size() && "The size of the vectors are not equal");

    size_t n = vec_1.size();

    for (size_t i = 0; i < n; i++) {
        if (vec_1[i] > vec_2[i]) return false; 
        comparison_counter++;
    }

    return true;
}


std::vector<int> vec_add (const std::vector<int> &vec_1, const std::vector<int> &vec_2) {
    assert(vec_1.size() == vec_2.size() && "The size of the vectors are not equal");
    
    size_t n = vec_1.size();
    std::vector<int> result(n);

    for (size_t i = 0; i < n; i++) {
        result[i] = vec_1[i] + vec_2[i]; 
    }
    
    return result;
}


std::vector<int> vec_add_max (
    const std::vector<int> &vec_1, 
    const std::vector<int> &vec_2, 
    const std::vector<int> &lower_bound
) {
    assert(vec_1.size() == vec_2.size() && "The size of the vectors are not equal");
    
    size_t n = vec_1.size();
    std::vector<int> result(n);

    for (size_t i = 0; i < n; i++) {
        result[i] = std::max(lower_bound[i], vec_1[i] + vec_2[i]); 
    }
    
    return result;
}