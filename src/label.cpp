#include "label.hpp"


void print_label(LabelPtr l) {
    std::cout << "vertex: " << l->vertex << std::endl;
    std::cout << "heuristic: " << l->estimate_remaining_cost << std::endl;
    std::cout << "cost: " << l->cost << std::endl;
    std::cout << "queue rank: " << l->cost + l->estimate_remaining_cost << std::endl;
}