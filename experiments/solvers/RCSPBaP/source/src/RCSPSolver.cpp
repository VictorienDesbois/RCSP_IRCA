/**
 *
 * This file IrcaSolver.cpp is a part of BaPCod - a generic Branch-And-Price Code.
 * https://bapcod.math.u-bordeaux.fr
 *
 * Inria Bordeaux, All Rights Reserved. 
 * See License.pdf file for license terms.
 * 
 * This file is available only for academic use. 
 * For other uses, please contact stip-bso@inria.fr.
 *
 **/

#include "IrcaSolver.h"
#include "Data.h"

rcsp::IrcaSolver::IrcaSolver(BcFormulation spForm) : spForm(std::move(spForm))
#ifdef BCP_RCSP_IS_FOUND
    , oracle(nullptr)
#endif
{
	BcNetwork network(spForm);

    BcNetworkResource res0(network, 0);
    res0.setAsMainResource();
    std::vector<BcNetworkResource> resources;
    resources.push_back(res0);

    for (int i = 1; i < data.nbResources; i++) {
        BcNetworkResource current_res(network, i);
        if (!data.resources_prop[i]) {
            current_res.setAsNonDisposableResource();     
        }
        resources.push_back(current_res);
    }

    buildVertices(network, resources);
	buildArcs(network, resources);

#ifdef BCP_RCSP_IS_FOUND
    oracle = new BcRCSPFunctor(spForm);
#else
    std::cerr << "Cannot use BcRCSPFunctor (VRPSolver extension) as the BCP_RCSP library is not found." << std::endl;
    std::cerr << "Please extract rcsp.zip in BapcodFramework/Tools, keep only the appropriate library file from the lib folder, and rerun CMake." << std::endl;
    exit(1);
#endif
}

void rcsp::IrcaSolver::buildVertices(BcNetwork & network, std::vector<BcNetworkResource> & resources)
{
    // Create vertices for all nodes in the graph
	for (int nodeId = 0; nodeId < data.nbNodes; ++nodeId)
	{
		BcVertex vertex = network.createVertex();
        vertices.push_back(vertex);

		if (nodeId == data.sourceNode)
        {
            network.setPathSource(vertex);
        }
		else if (nodeId == data.sinkNode)
        {
		    network.setPathSink(vertex);
        }
	}
}

void rcsp::IrcaSolver::buildArcs(BcNetwork & network, std::vector<BcNetworkResource> & resources)
{
    // Create arc variables for the formulation
    BcVarArray xVar(spForm, "ARC");
    
    // Create arcs from the data structure
	for (size_t arcIdx = 0; arcIdx < data.arcs.size(); ++arcIdx)
	{
        const Arc & arc = data.arcs[arcIdx];
        
        // Create network arc with cost = 0 (cost is in the master problem)
        BcArc networkArc = network.createArc(arc.fromNode, arc.toNode, 0.0);
        
        // Link the arc to a decision variable
        networkArc.arcVar((BcVar)xVar[data.arcs[arcIdx].fromNode][data.arcs[arcIdx].toNode]);

        // Set resource consumptions for each resource defined on this arc
        for (size_t resIdx = 0; resIdx < arc.resources.size() && resIdx < resources.size(); ++resIdx)
        {
            const ResourceSpec & resSpec = arc.resources[resIdx];
            
            // std::cout << "Setup resources: " << resSpec.consumption << "," << resSpec.lowerBound << "," << resSpec.upperBound << std::endl;

            resources[resIdx].setArcConsumption(networkArc, resSpec.consumption);
            resources[resIdx].setArcConsumptionLB(networkArc, resSpec.lowerBound);
            resources[resIdx].setArcConsumptionUB(networkArc, resSpec.upperBound);
        }
	}

    // std::cout << "Arc are inserted" << std::endl;
}


