#pragma once
#include <limits.h>
#include <string>
#include "graph.hpp"


class GraphImporter {
public:
    static Graph load_from_xy(const std::string &filename, std::vector<int> resource_upper_bounds);

    static Graph load_from_rcsp_disposable_only(const std::string &filename, std::vector<int> &resource_upper_bounds, int source, int target);

    static Graph load_from_rcsp(const std::string &filename);

private:
    static Graph create_rcsp_graph(const std::string &filename, std::vector<int> &resource_upper_bounds, int s, int t);
};
