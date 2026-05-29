#pragma once
#include <cfloat>
#include <cmath>
#include <climits>
#include <stdint.h>
#include <vector>
#include <string>
#include <stdint.h>
#include "graph.hpp"



struct Label {
    bool to_remove = false;
    VertexId vertex;
    Cost cost;
    Cost estimate_remaining_cost;
    std::vector<int> resource_acc;
    std::vector<int> disp_resource_acc;
    std::shared_ptr<Label> parent;
    uint arc_id;
};

using LabelPtr = std::shared_ptr<Label>;

void print_label(LabelPtr l);


