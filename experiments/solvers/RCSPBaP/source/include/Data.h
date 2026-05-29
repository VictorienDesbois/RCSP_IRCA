#ifndef RCSP_DATA_H
#define RCSP_DATA_H

#include "Singleton.h"

#include <vector>
#include <string>
#include <set>
#include <limits>
#include <cmath>

namespace rcsp
{

    // Simple RCSP graph structures
    struct ResourceSpec
    {   
        bool disposable;
        double consumption;
        double lowerBound;
        double upperBound;
        
        ResourceSpec(bool disposable = true, double c = 0.0, double lb = 0.0, double ub = 1e12) 
            : disposable(disposable), consumption(c), lowerBound(lb), upperBound(ub) {}
    };

    struct Arc
    {
        int fromNode;
        int toNode;
        std::vector<ResourceSpec> resources;  // resource specs indexed by resource id
        int cost;
        
        Arc(int from = -1, int to = -1) : fromNode(from), toNode(to) {}
    };

    struct Node
    {
        int id;
        
        Node(int nodeId = -1) : id(nodeId) {}
    };

    class Data : public Singleton<Data>
	{
		friend class Singleton<Data>;
	public:

		std::string name;
        
        // RCSP graph data
        int sourceNode;
        int sinkNode;
        int nbNodes;
        std::vector<Node> nodes;
        std::vector<Arc> arcs;
        std::vector<bool> resources_prop;
        int nbResources;

	private: 
		Data() :
		    name(), sourceNode(-1), sinkNode(-1), nbNodes(0), nbResources(0)
		{}
	};
}

#endif
